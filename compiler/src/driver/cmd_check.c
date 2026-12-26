#include "cmd_sema.h"

#include "cmds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sema/tcfg.h"

#include "diag.h"
#include "inject.h"
#include "driver/proof_hook.h"
#include "driver/paths.h"
#include "driver/sumry.h"
#include "target.h"
#include "options.h"
#include "sema/sema.h"
#include "sema/resolve.h"
#include "sema/typeck.h"
#include "sema/modules.h"
#include "lower/view.h"
#include "sema/gen_hir.h"   /* generics_plugin, stage_generics_unit */
#include "check/check.h"    /* borrowck_plugin */
#include "conc/conc.h"      /* conc_plugin */
#include "dyn/dyn.h"        /* dyn_plugin */
#include "sema/prelude.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "strbuf.h"
#include "session.h"
#include "sema/cinclude.h"
#include "lower/cwriter.h"
#include "lower/ctype.h"
#include "lower/emit_cinclude.h"
#include "lower/emit_foreign.h"
#include "sema/tc.h"
#include "base/arena.h"
#include "lower/emit.h"

static bool visible_user_unit(const HirUnit *u, const HirUnit *main) {
    if (!u || u == main || u->file == (main ? main->file : u->file))
        return false;
    /* Check imported project units; toolchain/standard units are already
       compiled interfaces (and test stubs omit laws). */
    return !unit_is_compiler_provided(u) && !unit_in_std_dir(u);
}

static bool typeck_stage(const char *after) {
    return !after || strcmp(after, "typeck") == 0;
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
   the header bytes). The record is filled by the resolver; nothing is
   re-derived here, so the dump shows what staleness and the emitter read. */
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
/* The checks the emitter writes as `sc_layout_chk_N` typedefs: what a
 * `compile` produces for every aggregate of the unit (size, align, and each
 * field offset). That is the set to print here. `u->layouts` holds the Q146
 * compile-time sizeof/alignof records instead; hir_layout.c appends to it and
 * no later stage calls those queries yet, so it stays empty for an ordinary
 * program. Running emit_type_defs fills the same writer a compile uses,
 * without writing C to stdout. */
static void dump_layout_checks(Sema *sema, const HirUnit *u, const TargetCfg *tcfg) {
    Tc *tc = tc_for_sema(sema);
    TyCtx *tctx = tc ? tc->tctx : NULL;
    const LayoutChk *c;
    LayoutModel m;
    EmitCx ecx;
    Arena *a;
    Cw *w;
    size_t n = 0;

    if (!u || !tctx)
        return;
    layout_model_from(tcfg, &m);
    w = cw_new(sema->arena, sema->map, srcmap_path(sema->map, u->file), false);
    cw_set_model(w, &m);
    ctype_bind(w, tctx, NULL);
    a = arena_new();
    memset(&ecx, 0, sizeof ecx);
    ecx.w = w;
    ecx.tc = tc;
    ecx.u = u;
    ecx.tctx = tctx;
    ecx.model = &m;
    ecx.arena = a;
    ecx.sema = sema;
    (void)emit_type_defs(&ecx, u);
    c = cw_checks(w, &n);
    for (size_t i = 0; i < n; i++) {
        const char *kind = "check";

        switch (c[i].kind) {
        case LC_WIDTH: kind = "width"; break;
        case LC_SIZE: kind = "size"; break;
        case LC_ALIGN: kind = "align"; break;
        case LC_OFFSET: kind = "offset"; break;
        }
        printf("layout-check %u %s: %s = %llu\n", c[i].id, kind,
               c[i].what ? c[i].what : "?", (unsigned long long)c[i].expect);
    }
    arena_free(a);
}

static void print_json_escaped(FILE *out, const char *p) {
    fputc('"', out);
    for (; p && *p; p++) {
        if (*p == '"' || *p == '\\') {
            fputc('\\', out);
            fputc(*p, out);
        } else if ((unsigned char)*p < 0x20) {
            fprintf(out, "\\u%04x", (unsigned char)*p);
        } else {
            fputc(*p, out);
        }
    }
    fputc('"', out);
}

static int check_one_file(Session *s, const SemaOpts *base_so, TargetCfg *tcfg,
                          const char *file_path) {
    SemaOpts so = *base_so;
    Sema *sema;
    HirUnit *u;
    int rc;

    so.tcfg = tcfg;
    sema = sema_new(&so);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (s->opt->lint_set[id])
            diags_set_lint(sema->diags, id, s->opt->lint[id]);
    u = sema_load_main(sema, file_path);
    if (!u) {
        /* With --json the diagnostic stream is stdout as NDJSON, on every
           path: writing it to stderr here split the stream across two
           handles (D-generics). The plain "cannot read" line stays on stderr,
           which carries no JSON. */
        diags_print(sema->diags, s->opt->json ? stdout : stderr, s->opt->json);
        fprintf(stderr, "craft: error: cannot read %s\n", file_path);
        sema_free(sema);
        return 2;
    }
    if (s->opt->ninject) {
        Inject *inj = xcalloc(s->opt->ninject, sizeof *inj);
        size_t i;

        for (i = 0; i < s->opt->ninject; i++) {
            char err[256];

            if (!inject_parse(s->opt->inject[i], &inj[i], err, sizeof err)) {
                fprintf(stderr, "craft: error: %s\n", err);
                for (size_t k = 0; k < i; k++)
                    inject_free(&inj[k]);
                free(inj);
                sema_free(sema);
                return 2;
            }
        }
        for (i = 0; i < s->opt->ninject; i++) {
            size_t len = 0;

            (void)srcmap_text(sema->map, u->file, &len);
            if (inj[i].off > len) {
                fprintf(stderr, "craft: error: --inject-diag offset %u is past the end of %s\n",
                        (unsigned)inj[i].off, file_path);
                for (size_t k = 0; k < s->opt->ninject; k++)
                    inject_free(&inj[k]);
                free(inj);
                sema_free(sema);
                return 2;
            }
            inject_apply(sema->diags, u->file, &inj[i]);
        }
        for (i = 0; i < s->opt->ninject; i++)
            inject_free(&inj[i]);
        free(inj);
    }
    ct_install(sema);
    rc = unit_process(sema, u);
    if (rc == 0 && !(s->opt->stop_after && strcmp(s->opt->stop_after, "resolve") == 0)) {
        /* the ct stage: evaluate every top-level constant */
        for (uint32_t i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];
            const CtVal *v = NULL;

            if (d && d->kind == DK_CONST)
                (void)ct_eval_const(sema, d, &v);
        }
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0 && typeck_stage(s->opt->stop_after)) {
        typeck_plugin.install(sema);
        generics_plugin.install(sema);   /* before the bodies are typed */
        borrowck_plugin.install(sema);   /* CheckCx state and the Send/Sync hook */
        conc_plugin.install(sema);       /* structured concurrency typing & SIR builders */
        dyn_plugin.install(sema);        /* pragma(dynamic) hooks & list/map literals */
        /* collect the requirements/implementations and install the generics stage's
           TcGenHooks before typeck types bodies: a call to a generic resolves its
           `where` clauses against the tables. The table-backed SatHost goes
           in lazily at the first generic item during typeck (or in
           gen_check_unit for a unit with none); see gen_driver.c's ordering
           note. */
        {
            GenCtx *g = gen_ctx(sema);

            if (g)
                (void)gen_prepare_unit(g, genh_unit_handle(u));
        }
        (void)sema_check_unit(sema, u);
        if (diags_count(sema->diags, SEV_ERROR) > 0)
            rc = 1;
        /* `check` must type-check imported source units as well as the entry
           unit; otherwise body errors in a dependency only appear at build
           time. Mirror build's front_end ordering (main first, then imported
           user units). */
        if (rc == 0) {
            GenCtx *g = gen_ctx(sema);
            uint32_t i;

            for (i = 0; i < sema->nmods; i++) {
                Module *m = sema->mods[i];
                HirUnit *mu = m ? m->unit : NULL;

                if (!visible_user_unit(mu, u))
                    continue;
                if (!m->loaded)
                    (void)unit_process(sema, mu);
                mu = m->unit;
                if (!mu)
                    continue;
                if (g)
                    (void)gen_prepare_unit(g, genh_unit_handle(mu));
                for (uint32_t k = 0; k < mu->items.n; k++) {
                    HirDef *d = mu->items.v[k];
                    const CtVal *v = NULL;

                    if (d && d->kind == DK_CONST)
                        (void)ct_eval_const(sema, d, &v);
                }
                (void)sema_check_unit(sema, mu);
                if (rc == 0 && g &&
                    diags_count(sema->diags, SEV_ERROR) == 0)
                    (void)gen_check_unit(g, genh_unit_handle(mu));
                if (diags_count(sema->diags, SEV_ERROR) > 0)
                    rc = 1;
            }
        }
        /* the generics stage's generics stage, after the type checker's typeck. The two golden
           dumps are written to stdout after a clean unit. */
        if (rc == 0 && stage_generics_unit(sema, u, s->opt->dump_reqs,
                                           s->opt->dump_insts) > 0)
            rc = 1;
        /* the borrow checker's borrowck stage runs after the generics stage. The Stage row
           in pipeline.c covers the parse-only pipeline; the check command
           drives its stages directly, so it calls the same entry point. */
        if (rc == 0 && stage_check(s, u->file) > 0)
            rc = 1;
        if (rc == 0) {
            uint32_t i;

            for (i = 0; i < sema->nmods; i++) {
                Module *m = sema->mods[i];
                HirUnit *mu = m ? m->unit : NULL;

                if (!visible_user_unit(mu, u))
                    continue;
                if (stage_check_hu(s, mu) > 0) {
                    rc = 1;
                    break;
                }
            }
        }
    }
    if (s->opt->dump_layout_checks && u)
        dump_layout_checks(sema, u, tcfg);
    if (rc == 0 && s->opt->dump_craft_c) {
        struct Tc *tc = tc_for_sema(sema);
        TyCtx *tctx = tc ? tc->tctx : NULL;
        Cw *w = cw_new(sema->arena, sema->map,
                       srcmap_path(sema->map, u->file), false);
        EmitCx ecx;
        bool ok;

        memset(&ecx, 0, sizeof ecx);
        ecx.w = w;
        ecx.tctx = tctx;
        ecx.sema = sema;
        if (tctx)
            ctype_bind(w, tctx, NULL);
        ok = emit_cinclude(&ecx, u);
        if (ok)
            ok = emit_foreign_includes(&ecx, u);
        if (ok)
            ok = emit_foreign_protos(&ecx, u);
        cw_write(w, stdout);
        if (!ok) {
            if (ecx.err[0])
                fprintf(stderr, "craft: error: %s\n", ecx.err);
            rc = 1;
        }
    }
    if (s->opt->dump_consts) {
        for (uint32_t i = 0; i < u->items.n; i++) {
            HirDef *d = u->items.v[i];
            const CtVal *v = NULL;

            if (!d || d->kind != DK_CONST)
                continue;
            if (ct_eval_const(sema, d, &v) == 0 && v) {
                Sb sb;

                sb_init(&sb);
                ctv_print(&sb, v);
                printf("%s = %s\n", intern_str(sema->in, d->name, NULL), sb_str(&sb));
                sb_free(&sb);
            }
        }
    }
    if (s->opt->dump_cinclude)
        dump_cinclude(u);
    if (s->opt->dump_expanded && !s->opt->dump_hir) {
        hir_dump_unit(sema, u, stdout);
    }
    if (s->opt->dump_hir) {
        FILE *out = strcmp(s->opt->dump_hir, "-") == 0 ? stdout : fopen(s->opt->dump_hir, "w");

        if (!out) {
            fprintf(stderr, "craft: error: cannot write %s\n", s->opt->dump_hir);
            sema_free(sema);
            return 2;
        }
        if (sema->hooks.dump_hir)
            sema->hooks.dump_hir(sema, u, out);
        else
            hir_dump_unit(sema, u, out);
        if (out != stdout)
            fclose(out);
    }
    if (s->opt->stats) {
        uint64_t steps = 0;
        uint32_t consts = 0;

        ct_stats(&steps, &consts);
        fprintf(stderr, "stats: %u constants evaluated, %llu compile-time steps\n",
                consts, (unsigned long long)steps);
    }
    if (rc == 0 && proof_hook_requested(s->opt)) {
        int prc = proof_hook_run(s, sema, u, tcfg);
        if (prc != 0)
            rc = prc;
    }
    diags_print(sema->diags, s->opt->json ? stdout : stderr, s->opt->json);
    sema_free(sema);
    return rc == 0 ? 0 : 1;
}

int cmd_check(Session *s) {
    SemaOpts so;
    TargetCfg tcfg;
    Paths paths;
    int rc = 0;

    if (!s || !s->opt || (!s->opt->nfiles && !s->opt->batch)) {
        fputs("craft: error: check: no input file\n", stderr);
        return 2;
    }
    if (s->opt->json) {
        const char *bad = NULL;

        if (s->opt->dump_consts)
            bad = "--dump-consts";
        else if (s->opt->dump_expanded)
            bad = "--dump-expanded";
        else if (s->opt->dump_layout_checks)
            bad = "--dump-layout-checks";
        else if (s->opt->dump_cinclude)
            bad = "--dump-cinclude";
        else if (s->opt->dump_reqs)
            bad = "--dump-reqs";
        else if (s->opt->dump_insts)
            bad = "--dump-insts";
        else if (s->opt->dump_sir)
            bad = "--dump-sir";
        else if (s->opt->explain_drops)
            bad = "--explain-drops";
        else if (s->opt->dump_facts)
            bad = "--dump-facts";
        else if (s->opt->dump_hir && strcmp(s->opt->dump_hir, "-") == 0)
            bad = "--dump-hir -";
        if (bad) {
            fprintf(stderr,
                    "craft: error: %s writes plain text to stdout and cannot be used "
                    "with --json\n", bad);
            return 2;
        }
    }
    (void)paths_find(s->opt->argv0, &paths);
    so = (SemaOpts){ 0 };
    so.json = s->opt->json;
    so.incdirs = s->opt->incdirs;
    so.nincdirs = (uint32_t)s->opt->nincdirs;
    so.cc = s->opt->cc;
    so.cflags = s->opt->cc_flags;
    so.ncflags = (uint32_t)s->opt->ncc_flags;
    so.defs = s->opt->defs;
    so.ndefs = (uint32_t)s->opt->ndefs;
    so.undefs = s->opt->undefs;
    so.nundefs = (uint32_t)s->opt->nundefs;
    so.std_dir = (s->opt->std_dir && s->opt->std_dir[0]) ? s->opt->std_dir
                                                         : paths.std_dir;
    so.out_dir = s->opt->sci_dir;
    so.cache_root = s->opt->cache_dir;
    so.no_cache = s->opt->no_cache;
    so.no_write_iface = (!so.out_dir && so.no_cache);
    so.build_dir = s->opt->build_dir;
    so.fuel = s->opt->fuel;
    so.ct_eval_depth = (uint32_t)s->opt->ct_eval_depth;
    so.ct_nodes = s->opt->ct_nodes;
    so.no_rebuild = s->opt->no_rebuild;
    so.test_mode = s->opt->test_mode;
    so.trace_io = s->opt->trace_io;
    so.embed_allow = s->opt->embed_allow;
    so.nembed_allow = (uint32_t)s->opt->nembed_allow;
    so.embed_max = s->opt->embed_max;
    if (cmd_target_cfg(s->opt, &tcfg) != 0) {
        paths_free(&paths);
        return 2;
    }
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        paths_free(&paths);
        return 2;
    }
    sci_m6_register();

    if (!s->opt->batch) {
        rc = check_one_file(s, &so, &tcfg, s->opt->files[0]);
    } else if (s->opt->nfiles > 0) {
        for (size_t i = 0; i < s->opt->nfiles; i++) {
            const char *fp = s->opt->files[i];
            int frc;

            if (s->opt->json) {
                fputs("{\"batch_file\":", stdout);
                print_json_escaped(stdout, fp);
                fputs("}\n", stdout);
            } else {
                fprintf(stdout, "--- %s ---\n", fp);
            }
            frc = check_one_file(s, &so, &tcfg, fp);
            if (s->opt->json)
                fprintf(stdout, "{\"batch_rc\":%d}\n", frc);
            fflush(stdout);
            if (frc != 0)
                rc = 1;
        }
    } else {
        char line[4096];

        while (fgets(line, sizeof line, stdin)) {
            size_t n = strlen(line);
            int frc;

            while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
                line[--n] = '\0';
            if (n == 0)
                continue;
            if (s->opt->json) {
                fputs("{\"batch_file\":", stdout);
                print_json_escaped(stdout, line);
                fputs("}\n", stdout);
            } else {
                fprintf(stdout, "--- %s ---\n", line);
            }
            frc = check_one_file(s, &so, &tcfg, line);
            if (s->opt->json)
                fprintf(stdout, "{\"batch_rc\":%d}\n", frc);
            fflush(stdout);
            if (frc != 0)
                rc = 1;
        }
    }

    paths_free(&paths);
    target_free(&tcfg);
    return rc;
}
