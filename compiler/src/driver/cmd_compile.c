#include "cmd_sema.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cmds.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "diag.h"
#include "driver/target.h"
#include "inject.h"
#include "driver/paths.h"
#include "driver/sumry.h"
#include "driver/unit_pipe.h"
#include "driver/report.h"
#include "target.h"
#include "options.h"
#include "sema/fsutil.h"
#include "sema/cinclude.h"
#include "sema/interface.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/tcfg.h"
#include "session.h"
#include "ct/embed.h"

/* build_order.c's atomic interface writer. interface.h is not
   edited in this change, so the helper is declared here. */
int iface_write_atomic(Sema *s, const HirUnit *u, const char *path);

/* Write `FILE.crafti` for the processed unit. `iface_path_for` owns the
 * `--sci-dir`/beside-the-source policy, so the writer and `ensure_current`
 * always agree on where an interface lives. */
static int write_interface(Sema *sema, Module *m) {
    char *path = iface_path_for(sema, m);
    int rc;

    if (!path) {
        fputs("craft: error: compile: no interface path\n", stderr);
        return 2;
    }
    rc = iface_write_atomic(sema, m->unit, path);
    if (rc)
        fprintf(stderr, "craft: error: cannot write %s\n", path);
    free(path);
    return rc ? 2 : 0;
}

static int apply_injects(Sema *sema, const Options *o, HirUnit *u) {
    Inject *inj;
    size_t i;

    if (!o->ninject)
        return 0;
    inj = xcalloc(o->ninject, sizeof *inj);
    for (i = 0; i < o->ninject; i++) {
        char err[256];

        if (!inject_parse(o->inject[i], &inj[i], err, sizeof err)) {
            fprintf(stderr, "craft: error: %s\n", err);
            for (size_t k = 0; k < i; k++)
                inject_free(&inj[k]);
            free(inj);
            return 2;
        }
    }
    for (i = 0; i < o->ninject; i++) {
        size_t len = 0;

        (void)srcmap_text(sema->map, u->file, &len);
        if (inj[i].off > len) {
            fprintf(stderr, "craft: error: --inject-diag offset %u is past the end of %s\n",
                    (unsigned)inj[i].off, o->files[0]);
            for (size_t k = 0; k < o->ninject; k++)
                inject_free(&inj[k]);
            free(inj);
            return 2;
        }
        inject_apply(sema->diags, u->file, &inj[i]);
    }
    for (i = 0; i < o->ninject; i++)
        inject_free(&inj[i]);
    free(inj);
    return 0;
}

/* The root kind of a cinclude record, in the same words the interface
   record writes (sci_write.c:cinc_rec): 0 the unit's directory, 1 an `-I`
   directory, 2 the std directory, -1 a header only the C compiler finds. */
static const char *cinc_root_name(int kind) {
    switch (kind) {
    case 0: return "file";
    case 1: return "include";
    case 2: return "std";
    case -1: return "cc";
    default: return "include";
    }
}

/* `--dump-cinclude`: one line per cinclude record in source order, the same
   fields the `.crafti` `@cincs` section records (never an absolute path, never
   the header bytes). Mirrors cmd_check.c's dump so the bare flag (routed to
   `check` by main.c) and an explicit `compile --dump-cinclude` agree. */
static void dump_cinclude(const HirUnit *u) {
    if (!u)
        return;
    for (uint32_t i = 0; i < u->ncincs; i++) {
        const CincRec *r = &u->cincs[i];

        printf("cinclude %s %s root=%s rel=%s sha=%s macros=%s\n",
               r->name ? r->name : "?", r->quoted ? "quoted" : "bare",
               cinc_root_name(r->root_kind), r->rel ? r->rel : "",
               r->sha, r->macros);
    }
}

/* Write the build report when --report or --report=FILE was asked for. The
   report names the configuration, compiler, flags, bindings, prelude hashes,
   embedded files and extension uses of the compiled unit. */
static int write_report(const Options *o, Sema *sema, const HirUnit *u,
                        const TargetCfg *tcfg, const Paths *paths,
                        const CcInfo *cci) {
    CcInfo tmp;
    bool own = false;
    LinkSet set;
    ReportCtx ctx;
    const HirUnit *units[1];
    const char *names[1];
    int rc;

    if (!o->report && !o->report_file)
        return 0;
    if (!cci) {
        const char *cc = o->cc && *o->cc ? o->cc : getenv("CC");

        if (!cc || !*cc)
            cc = "cc";
        memset(&tmp, 0, sizeof tmp);
        if (!cc_probe(cc, &tmp, sema->diags)) {
            (void)srcmap_add(sema->map, "<command line>", "", 0);
            return 2;
        }
        cci = &tmp;
        own = true;
    }
    memset(&set, 0, sizeof set);
    (void)link_set_compute(NULL, 0, "main", tcfg, &set);
    units[0] = u;
    names[0] = u && u->mod && u->mod->rel && *u->mod->rel
                   ? u->mod->rel : srcmap_path(sema->map, u ? u->file : 0);
    memset(&ctx, 0, sizeof ctx);
    ctx.opt = o;
    ctx.cfg = tcfg;
    ctx.cc = cci;
    ctx.paths = paths;
    ctx.set = &set;
    ctx.units = units;
    ctx.unit_names = names;
    ctx.nunits = 1;
    ctx.sema = sema;
    rc = report_emit(&ctx);
    if (own) {
        free(tmp.path);
        free(tmp.name);
        free(tmp.version);
    }
    return rc;
}

int cmd_compile(Session *s) {
    const Options *o = s ? s->opt : NULL;
    SemaOpts so;
    Paths paths;
    Sema *sema;
    HirUnit *u;
    TargetCfg tcfg;
    CcInfo cci;
    bool have_cc = false;
    int rc;

    if (!o || !o->nfiles) {
        fputs("craft: error: compile: no input file\n", stderr);
        return 2;
    }
    /* the parser's parse-only and dump modes still belong to the stage pipeline. */
    if (o->parse_only || o->dump_ast || o->dump_tokens)
        return cmd_pipeline(s);

    /* `--json` makes stdout one NDJSON stream; the build report and the
       dump below are plain text on stdout, so writing them together would
       break every reader of the stream (the same rule as cmd_check). */
    if (o->json && ((o->report && !o->report_file) || o->dump_cinclude)) {
        fprintf(stderr,
                "craft: error: %s writes plain text to stdout and cannot be used "
                "with --json\n",
                o->dump_cinclude ? "--dump-cinclude" : "--report");
        return 2;
    }

    if (cmd_target_cfg(o, &tcfg) != 0)
        return 2;
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        return 2;
    }
    memset(&cci, 0, sizeof cci);
    if (o->cc && (have_cc = cc_probe(o->cc, &cci, s->diags)) == false) {
        /* A probe that cannot run the C compiler is a failure of the command
           line, and cc_probe already recorded it (E410/E409). It was dropped
           here: `--cc /bin/false` then either succeeded silently or failed
           later with an unrelated E600-slice or a stale-configuration
           verdict, because the unusable compiler left the configuration hash
           with the "unknown" family (D-parser). The position is Pos{0,0} and
           diags_print resolves every position through the SrcMap, which still
           has no file, so the command line is entered first (as
           cmd_cc_flags_check does for its own E409). */
        (void)srcmap_add(s->map, "<command line>", "", 0);
        diags_print(s->diags, o->json ? stdout : stderr, o->json);
        target_free(&tcfg);
        return 2;
    }

    (void)paths_find(o->argv0, &paths);
    so = (SemaOpts){ 0 };
    so.json = o->json;
    so.incdirs = o->incdirs;
    so.nincdirs = (uint32_t)o->nincdirs;
    so.cc = o->cc;
    so.cflags = o->cc_flags;
    so.ncflags = (uint32_t)o->ncc_flags;
    so.defs = o->defs;
    so.ndefs = (uint32_t)o->ndefs;
    so.undefs = o->undefs;
    so.nundefs = (uint32_t)o->nundefs;
    so.std_dir = (o->std_dir && o->std_dir[0]) ? o->std_dir : paths.std_dir;
    so.out_dir = o->sci_dir;
    so.cache_root = o->cache_dir;
    so.no_cache = o->no_cache;
    so.build_dir = o->build_dir;
    so.fuel = o->fuel;
    so.ct_eval_depth = (uint32_t)o->ct_eval_depth;
    so.ct_nodes = o->ct_nodes;
    so.no_rebuild = o->no_rebuild;
    so.test_mode = o->test_mode;
    so.trace_io = o->trace_io;
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    if (have_cc)
        so.cc_info = (const struct CcInfo *)(const void *)&cci;
    sci_m6_register();
    sema = sema_new(&so);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (o->lint_set[id])
            diags_set_lint(sema->diags, id, o->lint[id]);

    u = sema_load_main(sema, o->files[0]);
    if (!u) {
        /* As in cmd_check: --json puts diagnostics on stdout as NDJSON, and
           only the plain reason stays on stderr (D-generics). */
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        fprintf(stderr, "craft: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        if (have_cc) {
            free(cci.path);
            free(cci.name);
            free(cci.version);
        }
        target_free(&tcfg);
        return 2;
    }
    if ((rc = apply_injects(sema, o, u)) != 0) {
        sema_free(sema);
        paths_free(&paths);
        if (have_cc) {
            free(cci.path);
            free(cci.name);
            free(cci.version);
        }
        target_free(&tcfg);
        return rc;
    }

    ct_install(sema);
    rc = u->ast ? unit_process(sema, u) : 1;
    if (rc == 0) {
        for (uint32_t i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];
            const CtVal *v = NULL;

            if (d && d->kind == DK_CONST)
                (void)ct_eval_const(sema, d, &v);
        }
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0) {
        UnitOut uout = { 0 };

        rc = unit_pipe_lower(s, sema, u, &uout);
    }
    if (rc == 0 && o->dump_sci) {
        if (sci_write(sema, u, stdout) != 0) {
            fputs("craft: error: cannot write interface\n", stderr);
            rc = 2;
        }
    } else if (rc == 0 && u->mod) {
        rc = write_interface(sema, u->mod);
    }
    if (o->dump_cinclude)
        dump_cinclude(u);
    /* a report file that cannot be written is an I/O failure (exit 2) */
    if (rc == 0) {
        int rrc = write_report(o, sema, u, &tcfg, &paths, have_cc ? &cci : NULL);

        if (rrc)
            rc = rrc;
    }

    diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (diags_count(s->diags, SEV_ERROR) > 0)
        diags_print(s->diags, o->json ? stdout : stderr, o->json);
    sema_free(sema);
    paths_free(&paths);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    target_free(&tcfg);
    return rc == 0 ? 0 : (rc == 2 ? 2 : 1);
}
