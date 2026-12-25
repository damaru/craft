#include "cmd_sema.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "base/arena.h"
#include "conc/conc.h"
#include "dyn/dyn.h"
#include "ct/ct.h"
#include "ct/value.h"
#include "diag.h"
#include "driver/build.h"
#include "driver/ccdrv.h"
#include "driver/ccerr.h"
#include "driver/hdr_emit.h"
#include "driver/link.h"
#include "driver/paths.h"
#include "driver/report.h"
#include "driver/sumry.h"
#include "driver/target.h"
#include "driver/unit_pipe.h"
#include "cmds.h"
#include "lower/ctype.h"
#include "lower/cwriter.h"
#include "lower/emit.h"
#include "options.h"
#include "sema/fsutil.h"
#include "sema/gen_hir.h"
#include "sema/modules.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/tc.h"
#include "sema/tcfg.h"
#include "sema/typeck.h"
#include "session.h"
#include "target.h"

static char *dup_str(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static char *unit_name(const char *path) {
    const char *base = strrchr(path, '/');
    char *name;

    base = base ? base + 1 : path;
    name = dup_str(base);
    {
        char *dot = strrchr(name, '.');

        if (dot && dot != name)
            *dot = 0;
    }
    return name;
}

static bool user_unit(const HirUnit *u, const HirUnit *main) {
    if (!u || u == main)
        return false;
    if (!unit_is_compiler_provided(u) && !unit_in_std_dir(u))
        return true;
    return unit_in_std_dir(u) && lv_unit_has_runtime_defs(u);
}

static int front_end(Sema *sema, const char *path, HirUnit **out) {
    HirUnit *u;
    int rc;

    u = sema_load_main(sema, path);
    if (!u)
        return 2;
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
        GenCtx *g;

        typeck_plugin.install(sema);
        generics_plugin.install(sema);
        conc_plugin.install(sema);
        dyn_plugin.install(sema);
        g = gen_ctx(sema);
        if (g)
            (void)gen_prepare_unit(g, genh_unit_handle(u));
        (void)sema_check_unit(sema, u);
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
        if (rc == 0 && g &&
            gen_check_unit(g, genh_unit_handle(u)) > 0)
            rc = 1;
    }
    if (rc == 0) {
        GenCtx *g = gen_ctx(sema);
        uint32_t i;

        for (i = 0; i < sema->nmods; i++) {
            HirUnit *mu = sema->mods[i]->unit;

            if (!user_unit(mu, u))
                continue;
            if (!sema->mods[i]->loaded)
                (void)unit_process(sema, mu);
            if (g)
                (void)gen_prepare_unit(g, genh_unit_handle(mu));
            (void)sema_check_unit(sema, mu);
            if (g && diags_count(sema->diags, SEV_ERROR) == 0)
                (void)gen_check_unit(g, genh_unit_handle(mu));
        }
        rc = diags_count(sema->diags, SEV_ERROR) > 0 ? 1 : 0;
    }
    if (rc == 0)
        *out = u;
    return rc;
}

static const char *build_cc(const Options *o) {
    const char *cc = o->cc && *o->cc ? o->cc : NULL;

    if (!cc || !*cc)
        cc = getenv("CRAFT_CC");
    if (!cc || !*cc)
        cc = getenv("CC");
    return cc && *cc ? cc : "cc";
}

static int run_program(const char *prog, char *const argv[]) {
    pid_t pid = fork();
    int st;

    if (pid < 0)
        return 127;
    if (pid == 0) {
        if (strchr(prog, '/'))
            execv(prog, argv);
        else {
            size_t n = strlen(prog) + 3;
            char *rel = xmalloc(n);

            snprintf(rel, n, "./%s", prog);
            execv(rel, argv);
            _exit(127);
        }
    }
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return 127;
    if (WIFEXITED(st))
        return WEXITSTATUS(st);
    if (WIFSIGNALED(st))
        return 128 + WTERMSIG(st);
    return 127;
}

static const char *build_unit_label(Sema *sema, const HirUnit *u) {
    if (u && u->mod && u->mod->rel && *u->mod->rel)
        return u->mod->rel;
    if (u && sema && sema->map)
        return srcmap_path(sema->map, u->file);
    return "?";
}

static int emit_build_report(Session *s, Sema *sema, HirUnit *main_u,
                             const TargetCfg *tcfg, const Paths *paths,
                             const Options *o) {
    const HirUnit **units = NULL;
    const char **names = NULL;
    size_t cap = 1 + (sema ? sema->nmods : 0), n = 0;
    CcInfo cci;
    bool have_cc = false;
    LinkSet set;
    ReportCtx ctx;
    int rc;

    if (!o || (!o->report && !o->report_file))
        return 0;
    if (o->json && o->report && !o->report_file) {
        fputs("craft: error: --report writes plain text to stdout and cannot "
              "be used with --json\n", stderr);
        return 2;
    }
    units = xcalloc(cap, sizeof *units);
    names = xcalloc(cap, sizeof *names);
    if (main_u) {
        units[n] = main_u;
        names[n] = build_unit_label(sema, main_u);
        n++;
    }
    if (sema) {
        uint32_t i;

        for (i = 0; i < sema->nmods; i++) {
            HirUnit *mu = sema->mods[i] ? sema->mods[i]->unit : NULL;
            bool seen = false;
            size_t j;

            if (!mu)
                continue;
            for (j = 0; j < n; j++)
                if (units[j] == mu) {
                    seen = true;
                    break;
                }
            if (seen)
                continue;
            units[n] = mu;
            names[n] = build_unit_label(sema, mu);
            n++;
        }
    }
    memset(&cci, 0, sizeof cci);
    if (cc_probe(build_cc(o), &cci, s ? s->diags : NULL)) {
        have_cc = true;
    } else {
        if (s) {
            (void)srcmap_add(s->map, "<command line>", "", 0);
            diags_print(s->diags, o->json ? stdout : stderr, o->json);
        }
        free(units);
        free(names);
        return 2;
    }
    memset(&set, 0, sizeof set);
    (void)link_set_compute(NULL, 0, "main", tcfg, &set);
    memset(&ctx, 0, sizeof ctx);
    ctx.opt = o;
    ctx.cfg = tcfg;
    ctx.cc = have_cc ? &cci : NULL;
    ctx.paths = paths;
    ctx.set = &set;
    ctx.units = (const HirUnit *const *)units;
    ctx.unit_names = (const char *const *)names;
    ctx.nunits = n;
    ctx.sema = sema;
    rc = report_emit(&ctx);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    free(units);
    free(names);
    return rc;
}

static const char *prim_c_type(const Type *t) {
    if (!t)
        return "void";
    if (t->kind == TY_PRIM) {
        switch ((PrimKind)t->prim) {
        case P_VOID: return "void";
        case P_BOOL: return "bool";
        case P_I8: return "int8_t";
        case P_I16: return "int16_t";
        case P_I32: return "int32_t";
        case P_I64: return "int64_t";
        case P_U8: return "uint8_t";
        case P_U16: return "uint16_t";
        case P_U32: return "uint32_t";
        case P_U64: return "uint64_t";
        case P_ISIZE: return "ptrdiff_t";
        case P_USIZE: return "size_t";
        case P_F32: return "float";
        case P_F64: return "double";
        case P_C_INT: return "int";
        case P_C_UINT: return "unsigned int";
        case P_C_LONG: return "long";
        case P_C_ULONG: return "unsigned long";
        case P_C_CHAR: return "char";
        default: break;
        }
    }
    if (t->kind == TY_PTR)
        return "void *";
    return "intptr_t";
}

static int emit_ffi_header(Sema *sema, HirUnit *u, const char *path) {
    Arena *a = arena_new();
    HdrFnProto *fns = NULL;
    size_t nfns = 0, cap = 0;
    uint32_t i, j;
    HdrSpec spec;
    int rc;

    for (i = 0; u && i < u->items.n; i++) {
        const HirDef *d = u->items.v[i];
        const Type *ft;
        Sb ps;

        if (!d || d->kind != DK_FN || !(d->flags & DF_EXPORT_C))
            continue;
        ft = d->ty;
        if (!ft || ft->kind != TY_FN)
            continue;
        if (nfns == cap) {
            cap = base_cap_grow(cap, cap + 1, sizeof *fns, "emit_ffi_header");
            fns = base_realloc_n(fns, cap, sizeof *fns, "emit_ffi_header");
        }
        fns[nfns].ret_c = prim_c_type(ft->elem);
        fns[nfns].cname = (lv_def_cname(d) && lv_def_cname(d)[0])
            ? lv_def_cname(d)
            : intern_str(sema->in, d->name, NULL);
        sb_init(&ps);
        if (ft->n == 0) {
            sb_puts(&ps, "void");
        } else {
            for (j = 0; j < ft->n; j++) {
                if (j > 0)
                    sb_puts(&ps, ", ");
                sb_printf(&ps, "%s p%u", prim_c_type(ft->kids[j]), (unsigned)j);
            }
        }
        fns[nfns].params_c = arena_strndup(a, sb_str(&ps), ps.n);
        sb_free(&ps);
        nfns++;
    }
    memset(&spec, 0, sizeof spec);
    spec.guard = "CRAFT_EXPORTS_H";
    spec.fns = fns;
    spec.nfns = nfns;
    rc = hdr_emit_file(&spec, path);
    free(fns);
    arena_free(a);
    return rc == 0 ? 0 : 2;
}

static int build_library(const Options *o, const BuildPlan *plan,
                         const Paths *paths, const char *out_path) {
    size_t n = build_plan_count(plan), i;
    bool is_shared = strcmp(o->emit_lib, "shared") == 0;
    char **argv = xcalloc(n + 16, sizeof *argv);
    size_t ac = 0;
    char *inc_rt = NULL;
    CcRun r;
    int st;

    if (is_shared) {
        argv[ac++] = dup_str(build_cc(o));
        argv[ac++] = dup_str("-shared");
        argv[ac++] = dup_str("-fPIC");
        argv[ac++] = dup_str("-std=c99");
        if (paths && paths->rt_include) {
            inc_rt = xmalloc(strlen(paths->rt_include) + 3);
            sprintf(inc_rt, "-I%s", paths->rt_include);
            argv[ac++] = inc_rt;
        }
        argv[ac++] = dup_str("-o");
        argv[ac++] = dup_str(out_path);
        for (i = 0; i < n; i++) {
            const char *nm;

            if (build_plan_skip(plan, i))
                continue;
            nm = build_plan_name(plan, i);
            if (nm && *nm) {
                char *cp = build_unit_path(o, nm, ".c");

                if (fs_is_regular(cp))
                    argv[ac++] = cp;
                else
                    free(cp);
            }
        }
    } else {
        argv[ac++] = dup_str("ar");
        argv[ac++] = dup_str("rcs");
        argv[ac++] = dup_str(out_path);
        for (i = 0; i < n; i++) {
            const char *nm;

            if (build_plan_skip(plan, i))
                continue;
            nm = build_plan_name(plan, i);
            if (nm && *nm) {
                char *op = build_unit_path(o, nm, ".o");

                if (fs_is_regular(op))
                    argv[ac++] = op;
                else
                    free(op);
            }
        }
    }
    argv[ac] = NULL;
    memset(&r, 0, sizeof r);
    st = cc_run(argv, &r);
    if (st != 0 && r.err && r.nerr)
        fputs(r.err, stderr);
    free(r.out);
    free(r.err);
    for (i = 0; i < ac; i++)
        free(argv[i]);
    free(argv);
    return st == 0 ? 0 : 2;
}


/* Compile every unit in the test closure in test mode to objects under
   OUT_DIR.  `craft test` uses this to link the generated TAP harness with
   std/test and other imported units (spec/lib/test.md §6.5).  The returned
   paths are heap-owned and freed by the caller. */
int cmd_test_build_objects(Session *s, const char *out_dir,
                           char ***paths_out, size_t *n_out) {
    const Options *o = s ? s->opt : NULL;
    SemaOpts so;
    Paths paths;
    Sema *sema;
    HirUnit *u = NULL;
    TargetCfg tcfg;
    BuildPlan *plan = NULL;
    BuildSummaries collect;
    BuildRunCtx ctx;
    CcInfo cci;
    Options bopt;
    int rc = 1;
    size_t i, n, outn = 0;
    char **outv = NULL;

    if (paths_out) *paths_out = NULL;
    if (n_out) *n_out = 0;
    if (!o || !o->nfiles || !paths_find(o->argv0, &paths))
        return 2;
    if (cmd_target_cfg(o, &tcfg) != 0) {
        paths_free(&paths);
        return 2;
    }
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        paths_free(&paths);
        return 2;
    }
    memset(&so, 0, sizeof so);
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
    so.force = o->force;
    so.test_mode = true;
    so.trace_io = o->trace_io;
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    sci_m6_register();
    sema = sema_new(&so);
    (void)srcmap_add(sema->map, "<command line>", "", 0);
    (void)prelude_load(sema);
    rc = front_end(sema, o->files[0], &u);
    diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (rc != 0) { rc = rc == 2 ? 2 : 1; goto done; }
    plan = build_plan_new(sema, o->files[0]);
    if (!plan) { rc = 1; goto done; }
    if (build_plan_count(plan) > 64) { rc = 2; goto done; }
    bopt = *o;
    bopt.test_mode = true;
    bopt.out_dir = (char *)out_dir;
    bopt.build_dir = (char *)out_dir;
    bopt.emit_c = false;
    bopt.emit_only = false;
    bopt.keep_c = true;
    memset(&cci, 0, sizeof cci);
    bopt.cc = build_cc(o);
    if (!cc_probe(bopt.cc, &cci, sema->diags)) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        rc = 2;
        goto done;
    }
    sema_free(sema);
    sema = NULL;
    memset(&collect, 0, sizeof collect);
    collect.a = arena_new();
    memset(&ctx, 0, sizeof ctx);
    ctx.opt = &bopt;
    ctx.cfg = &tcfg;
    ctx.cc = &cci;
    ctx.paths = &paths;
    ctx.collect = &collect;
    rc = build_run_plan(&ctx, plan);
    arena_free(collect.a);
    if (rc != 0)
        goto done;
    n = build_plan_count(plan);
    outv = xcalloc(n * 2 + 1, sizeof *outv);
    for (i = 0; i < n; i++) {
        const char *nm;
        char *op, *sp;
        if (build_plan_skip(plan, i))
            continue;
        nm = build_plan_name(plan, i);
        if (!nm || !*nm)
            continue;
        op = build_unit_path(&bopt, nm, ".o");
        if (fs_is_regular(op))
            outv[outn++] = op;
        else
            free(op);
        sp = build_unit_path(&bopt, nm, ".strict.o");
        if (fs_is_regular(sp))
            outv[outn++] = sp;
        else
            free(sp);
    }
    rc = 0;
done:
    if (rc == 0 && paths_out) {
        *paths_out = outv;
        if (n_out) *n_out = outn;
        outv = NULL;
    } else {
        for (i = 0; i < outn; i++) free(outv[i]);
        free(outv);
    }
    if (plan) build_plan_free(plan);
    if (sema) sema_free(sema);
    free(cci.path);
    free(cci.name);
    free(cci.version);
    target_free(&tcfg);
    paths_free(&paths);
    return rc;
}

int cmd_build_legacy(Session *s);

static bool use_legacy_build(const Options *o) {
    return o && o->emit_name && strcmp(o->emit_name, "legacy") == 0;
}

int cmd_build(Session *s) {
    const Options *o = s ? s->opt : NULL;
    SemaOpts so;
    Paths paths;
    Sema *sema;
    HirUnit *u = NULL;
    TargetCfg tcfg;
    BuildPlan *plan = NULL;
    Arena *sumarena = NULL;
    BuildSummaries collect;
    BuildRunCtx ctx;
    CcInfo cci;
    bool have_cc = false;
    Options bopt;
    LinkSet set;
    char *out = NULL;
    int rc;

    if (!o || !o->nfiles) {
        fputs("craft: error: build: no input file\n", stderr);
        return 2;
    }
    if (use_legacy_build(o))
        return cmd_build_legacy(s);
    if (cmd_target_cfg(o, &tcfg) != 0)
        return 2;
    if (cmd_cc_flags_check(s, &tcfg) != 0) {
        target_free(&tcfg);
        return 2;
    }
    if (!paths_find(o->argv0, &paths)) {
        fputs("craft: error: build: cannot locate the toolchain root\n", stderr);
        target_free(&tcfg);
        return 2;
    }

    memset(&so, 0, sizeof so);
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
    so.force = o->force;
    so.test_mode = o->test_mode;
    so.trace_io = o->trace_io;
    so.embed_allow = o->embed_allow;
    so.nembed_allow = (uint32_t)o->nembed_allow;
    so.embed_max = o->embed_max;
    so.tcfg = &tcfg;
    sci_m6_register();
    sema = sema_new(&so);
    (void)srcmap_add(sema->map, "<command line>", "", 0);
    (void)prelude_load(sema);
    for (LintId id = 0; id < LINT_COUNT; id++)
        if (o->lint_set[id])
            diags_set_lint(sema->diags, id, o->lint[id]);

    rc = front_end(sema, o->files[0], &u);
    diags_print(sema->diags, o->json ? stdout : stderr, o->json);
    if (rc != 0) {
        if (rc == 2)
            fprintf(stderr, "craft: error: cannot read %s\n", o->files[0]);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return rc == 2 ? 2 : 1;
    }

    plan = build_plan_new(sema, o->files[0]);
    if (!plan) {
        diags_print(sema->diags, o->json ? stdout : stderr, o->json);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return 1;
    }
    if (build_plan_count(plan) > 64) {
        fprintf(stderr, "craft: error: build: more than 64 units, which is "
                        "the most a build supports\n");
        build_plan_free(plan);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return 2;
    }
    rc = emit_build_report(s, sema, u, &tcfg, &paths, o);
    if (rc != 0) {
        build_plan_free(plan);
        sema_free(sema);
        paths_free(&paths);
        target_free(&tcfg);
        return rc;
    }

    bopt = *o;
    /* `build` writes objects into the `build/` default; the internal link
       step must look there too (link alone defaults to `sc-out/`). */
    if (!(bopt.out_dir && *bopt.out_dir) &&
        !(bopt.build_dir && *bopt.build_dir))
        bopt.build_dir = "build";
    memset(&cci, 0, sizeof cci);
    if (!o->emit_c && !o->emit_only) {
        bopt.cc = build_cc(o);
        if (!cc_probe(bopt.cc, &cci, sema->diags)) {
            diags_print(sema->diags, o->json ? stdout : stderr, o->json);
            build_plan_free(plan);
            sema_free(sema);
            paths_free(&paths);
            target_free(&tcfg);
            return 2;
        }
        have_cc = true;
    }
    if (o->rt_lib && *o->rt_lib) {
        free(paths.rt_lib);
        paths.rt_lib = dup_str(o->rt_lib);
    }
    memset(&collect, 0, sizeof collect);
    collect.a = arena_new();
    sumarena = collect.a;
    memset(&ctx, 0, sizeof ctx);
    ctx.opt = &bopt;
    ctx.cfg = &tcfg;
    ctx.cc = have_cc ? &cci : NULL;
    ctx.paths = &paths;
    ctx.diags = NULL;
    ctx.collect = &collect;

    if (o->emit_header && *o->emit_header) {
        rc = emit_ffi_header(sema, u, o->emit_header);
        if (rc != 0)
            goto done;
    }
    /* Release the front-end Sema (prelude + all imported ASTs/HIR) before
       compiling units in build_run_plan, which creates a fresh Sema per unit. */
    sema_free(sema);
    sema = NULL;
    u = NULL;

    rc = build_run_plan(&ctx, plan);
    if (rc != 0)
        goto done;

    if (o->emit_lib && *o->emit_lib) {
        const char *oname = o->out && *o->out ? o->out : NULL;
        char *defname = NULL;

        if (!oname) {
            defname = unit_name(o->files[0]);
            oname = defname;
        }
        out = dup_str(oname);
        rc = build_library(o, plan, &paths, out);
        free(defname);
        goto done;
    }

    if (o->emit_c || o->emit_only) {
        size_t n = build_plan_count(plan), i;

        for (i = 0; i < n; i++) {
            const char *nm;

            if (build_plan_skip(plan, i))
                continue;
            nm = build_plan_name(plan, i);
            if (nm && *nm) {
                char *cp = build_unit_path(o, nm, ".c");

                if (fs_is_regular(cp))
                    printf("%s\n", cp);
                free(cp);
            }
        }
        rc = 0;
        goto done;
    }

    {
        const char *oname = o->out && *o->out ? o->out : NULL;
        char *defname = NULL;

        memset(&set, 0, sizeof set);
        if (collect.n)
            (void)link_set_compute_objects(collect.v, collect.n, "main", &tcfg, &set);
        if (!oname) {
            defname = unit_name(o->files[0]);
            oname = defname;
        }
        out = dup_str(oname);
        rc = link_run(&ctx, plan, &set, out);
        free(defname);
        if (rc != 0)
            goto done;
        if (rc == 0 && o->run) {
            char **pargv = xcalloc(o->nfiles + 1, sizeof *pargv);
            size_t m = 0, i;

            pargv[m++] = out;
            for (i = 1; i < o->nfiles; i++)
                pargv[m++] = (char *)o->files[i];
            pargv[m] = NULL;
            rc = run_program(out, pargv);
            free(pargv);
        }
    }

done:
    free(out);
    if (sumarena)
        arena_free(sumarena);
    if (plan)
        build_plan_free(plan);
    if (have_cc) {
        free(cci.path);
        free(cci.name);
        free(cci.version);
    }
    sema_free(sema);
    paths_free(&paths);
    target_free(&tcfg);
    return rc;
}
