/* Linking a program: run the program checks, generate and compile
   sc_program_init, put every program object before the libcraft archives
   (thread, GC, OS, math, trap, platform, mem), and invoke the configured C
   compiler as the linker. Freestanding targets omit the hosted platform
   archive so the program must supply sc_platform_trap and
   sc_platform_abort; a missing hook is reported by ldmsg as E406 naming it.
   Exit status: 0 on success, 1 when a program check fails, 2 on an input,
   C compiler or linker failure. */

#include "link.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "ccerr.h"
#include "ccinv.h"
#include "ldmsg.h"
#include "paths.h"
#include "sema/fsutil.h"
#include "sema/hir.h"

typedef struct Inputs {
    char **v;
    size_t n, cap;
} Inputs;

static void input_push(Inputs *in, char *owned) {
    if (!owned)
        return;
    if (in->n + 2 > in->cap) {
        size_t cap = in->cap ? in->cap * 2 : 16;

        in->v = xrealloc(in->v, cap * sizeof *in->v);
        in->cap = cap;
    }
    in->v[in->n++] = owned;
    in->v[in->n] = NULL;
}

static void inputs_free(Inputs *in) {
    size_t i;

    for (i = 0; i < in->n; i++)
        free(in->v[i]);
    free(in->v);
    in->v = NULL;
    in->n = 0;
    in->cap = 0;
}

static char *dup_str(const char *s) {
    size_t n = strlen(s ? s : "") + 1;
    char *p = xmalloc(n);

    if (s)
        memcpy(p, s, n);
    else
        p[0] = '\0';
    return p;
}


/* Output paths follow the --out-dir layout (--out-dir, then --build-dir,
   then sc-out). These are kept local so the link runner does not pull in
   the build runner's per-unit compilation entry point. */
static char *link_out_dir(const Options *opt) {
    const char *d = NULL;
    char *p;
    size_t n;

    if (opt) {
        if (opt->out_dir && *opt->out_dir)
            d = opt->out_dir;
        else if (opt->build_dir && *opt->build_dir)
            d = opt->build_dir;
    }
    if (!d)
        d = "sc-out";
    n = strlen(d) + 1;
    p = xmalloc(n);
    memcpy(p, d, n);
    return p;
}

static char *link_unit_path(const Options *opt, const char *unit_name,
                            const char *ext) {
    char *dir = link_out_dir(opt);
    size_t dn = strlen(dir);
    size_t un = unit_name ? strlen(unit_name) : 0;
    size_t en = ext ? strlen(ext) : 0;
    char *p = xmalloc(dn + 1 + un + en + 1);

    memcpy(p, dir, dn);
    p[dn] = '/';
    if (un)
        memcpy(p + dn + 1, unit_name, un);
    if (en)
        memcpy(p + dn + 1 + un, ext, en);
    p[dn + 1 + un + en] = '\0';
    free(dir);
    return p;
}

static const char *base_name(const char *path) {
    const char *slash;

    if (!path)
        return NULL;
    slash = strrchr(path, '/');
    return slash ? slash + 1 : path;
}

static void link_diag(Diags *d, unsigned code, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    if (!d)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(d, SEV_ERROR, code, (Pos){ 0, 0 }, "%s", buf);
}

static bool name_clashes(const BuildPlan *plan, const char *name) {
    size_t i, n = build_plan_count(plan);

    for (i = 0; i < n; i++) {
        const char *u = build_plan_name(plan, i);

        if (u && strcmp(u, name) == 0)
            return true;
    }
    return false;
}

static char *init_basename(const BuildPlan *plan) {
    static const char *const fixed[] = {
        "sc_program_init", "__sc_program_init", "__sc_program_init_gen"
    };
    size_t i;
    char buf[64];
    unsigned k;

    for (i = 0; i < sizeof fixed / sizeof fixed[0]; i++)
        if (!name_clashes(plan, fixed[i]))
            return dup_str(fixed[i]);
    for (k = 1;; k++) {
        snprintf(buf, sizeof buf, "__sc_program_init_%u", k);
        if (!name_clashes(plan, buf))
            return dup_str(buf);
    }
}

/* Add a libcraft archive when it has been built. An absent archive is not
   an error here: if the program needs one of its members the linker reports
   the unresolved symbol, which ldmsg maps to E406. */
static void add_archive(Inputs *in, const Paths *paths, const char *group,
                        const char *name) {
    char *p;

    if (!paths || !group)
        return;
    if (name && strcmp(name, "none") == 0)
        return;
    p = paths_rt_archive(paths, group, name);
    if (p)
        input_push(in, p);
}

static void add_math_archives(Inputs *in, const Paths *paths,
                              const TargetCfg *cfg) {
    const char *name = cfg && cfg->binding_path[3] && *cfg->binding_path[3]
                           ? cfg->binding_path[3] : "system";
    const char *b = base_name(name);

    if (!b || strcmp(b, "none") == 0)
        return;
    if (strcmp(b, "core-math") == 0) {
        add_archive(in, paths, "math", "core");
        add_archive(in, paths, "math", "exact");
    } else if (strcmp(b, "system") == 0) {
        add_archive(in, paths, "math", "system");
        add_archive(in, paths, "math", "exact");
    } else {
        add_archive(in, paths, "math", b);
    }
}

static int collect_inputs(const BuildRunCtx *ctx, const BuildPlan *plan,
                          const LinkSet *set, const Paths *paths,
                          const char *init_obj, Inputs *in, Diags *d) {
    const Options *o = ctx->opt;
    const TargetCfg *cfg = ctx->cfg;
    size_t n = build_plan_count(plan), i;

    for (i = 0; i < n; i++) {
        const char *name = build_plan_name(plan, i);
        char *obj, *sobj;

        if (build_plan_skip(plan, i))
            continue;
        if (!name || !*name) {
            link_diag(d, E_406, "link: unit %zu has no output name", i + 1);
            return 2;
        }
        obj = link_unit_path(o, name, ".o");
        if (!fs_is_regular(obj)) {
            link_diag(d, E_404,
                      "link: object file '%s' for unit '%s' is missing",
                      obj, build_plan_rel(plan, i));
            free(obj);
            return 2;
        }
        input_push(in, obj);
        sobj = link_unit_path(o, name, ".strict.o");
        if (fs_is_regular(sobj))
            input_push(in, sobj);
        else
            free(sobj);
    }
    if (init_obj)
        input_push(in, dup_str(init_obj));

    /* Archives in link order: thread, dyn, GC, OS, math, trap, platform, mem.
       libsc_dyn.a calls sc_gc_alloc so it precedes libsc_gc_boehm.a. */
    if (set && set->thread) {
        const char *tn = set->thread_name && *set->thread_name
                             ? base_name(set->thread_name) : "single";

        add_archive(in, paths, "thread", tn);
    }
    /* libsc_json.a uses libsc_dyn.a (and via it the GC archive), so it
       precedes both on the link line. */
    add_archive(in, paths, "json", NULL);
    add_archive(in, paths, "dyn", NULL);
    if (set && set->gc) {
        const char *g = cfg ? cfg->binding_path[0] : NULL;
        const char *gn = g && *g ? base_name(g) : "boehm";

        add_archive(in, paths, "gc", gn);
    }
    if (set && set->os) {
        const char *on = set->os_name && *set->os_name
                             ? base_name(set->os_name)
                             : (cfg ? cfg->binding_path[2] : NULL);

        if (!on || !*on)
            on = "posix";
        add_archive(in, paths, "os", base_name(on));
    }
    /* OS-binding objects call the cancellation hooks of the thread binding;
       repeat its archive after the OS archive so those references resolve
       when the thread archive was not yet pulled by a program unit. */
    if (set && set->thread) {
        const char *tn = set->thread_name && *set->thread_name
                             ? base_name(set->thread_name) : "single";

        add_archive(in, paths, "thread", tn);
    }
    if (set && set->math)
        add_math_archives(in, paths, cfg);

    /* std/num's C99 float parsing helpers (sc_num_parse_f64/f32) are
       freestanding and referenced directly by generated units. */
    add_archive(in, paths, "num", NULL);

    /* std/test's assertion bridge and seed() are provided by the test
       runtime; static archives pull only the referenced functions. */
    add_archive(in, paths, "testrun", NULL);

    /* The trap archive is always on the line: static archives pull in only
       referenced members, so programs without traps link nothing. */
    add_archive(in, paths, "trap", NULL);
    if (cfg && cfg->hosted)
        add_archive(in, paths, "platform", NULL);
    if (cfg && !cfg->c_mem)
        add_archive(in, paths, "mem", NULL);
    return 0;
}

static bool write_text(const char *path, const char *text) {
    FILE *f = fopen(path, "wb");
    bool ok;

    if (!f)
        return false;
    ok = fputs(text, f) >= 0;
    if (fclose(f) != 0)
        ok = false;
    return ok;
}

static int compile_init(const BuildRunCtx *ctx, const Paths *paths, Diags *d,
                        const char *c_path, const char *obj_path) {
    const Options *o = ctx->opt;
    const TargetCfg *cfg = ctx->cfg;
    const CcInfo *cc = ctx->cc;
    CcInv inv;
    CcRun r;
    int st, rc = 0;

    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!cc_inv_compile(o, cfg, cc, paths, c_path, obj_path, FPM_STRICT,
                        &inv, d))
        return 2;
    st = cc_run(inv.argv, &r);
    if (st == -1) {
        link_diag(d, E_405, "cannot run C compiler '%s'",
                  inv.argc && inv.argv && inv.argv[0] ? inv.argv[0] : "cc");
        rc = 2;
    } else if (st != 0) {
        const char *text = r.err && r.nerr ? r.err : (r.out ? r.out : "");

        (void)ccerr_report(d, text,
                           cfg && cfg->name && *cfg->name ? cfg->name : "target",
                           NULL, 0, c_path);
        rc = 2;
    }
    free(r.out);
    free(r.err);
    cc_inv_free(&inv);
    return rc;
}

static int run_linker(const BuildRunCtx *ctx, const Paths *paths, Diags *d,
                      const Inputs *in, const char *out_path) {
    CcInv inv;
    CcRun r;
    const TargetCfg *cfg = ctx->cfg;
    int st, rc = 0;

    memset(&inv, 0, sizeof inv);
    memset(&r, 0, sizeof r);
    if (!cc_inv_link(ctx->opt, cfg, ctx->cc, paths, (const char *const *)in->v,
                     in->n, out_path, &inv, d))
        return 2;
    st = cc_run(inv.argv, &r);
    if (st == -1) {
        link_diag(d, E_405, "cannot run linker through C compiler '%s'",
                  inv.argc && inv.argv && inv.argv[0] ? inv.argv[0] : "cc");
        rc = 2;
    } else if (st != 0) {
        const char *text = r.err && r.nerr ? r.err : (r.out ? r.out : "");

        (void)ldmsg_report(d, text,
                           cfg && cfg->name && *cfg->name ? cfg->name : "target");
        remove(out_path);
        rc = 2;
    }
    free(r.out);
    free(r.err);
    cc_inv_free(&inv);
    return rc;
}

int link_run(const BuildRunCtx *ctx, const BuildPlan *plan, const LinkSet *set,
             const char *out_path) {
    const Options *o = ctx ? ctx->opt : NULL;
    const TargetCfg *cfg = ctx ? ctx->cfg : NULL;
    const Paths *paths = ctx ? ctx->paths : NULL;
    Paths own_paths;
    bool own_paths_used = false;
    SrcMap *own_map = NULL;
    Diags *d = ctx ? ctx->diags : NULL;
    bool own_diags = false;
    Inputs in;
    LinkCtx lc;
    LinkSet empty_set;
    char *init_name = NULL;
    char *init_c = NULL;
    char *init_obj = NULL;
    char *out = NULL;
    char *init_src = NULL;
    char *outdir = NULL;
    int rc = 0;

    memset(&in, 0, sizeof in);
    memset(&empty_set, 0, sizeof empty_set);
    if (!ctx || !plan)
        return 2;
    if (!paths) {
        if (!paths_find(o ? o->argv0 : NULL, &own_paths))
            memset(&own_paths, 0, sizeof own_paths);
        paths = &own_paths;
        own_paths_used = true;
    }
    if (!d) {
        own_map = srcmap_new();
        (void)srcmap_add(own_map, "<command line>", "", 0);
        d = diags_new(own_map);
        own_diags = true;
    }
    if (!set)
        set = &empty_set;
    if (out_path && *out_path) {
        out = dup_str(out_path);
    } else if (o && o->out && *o->out) {
        out = dup_str(o->out);
    } else {
        out = dup_str("a.out");
    }

    lc.plan = plan;
    lc.cfg = cfg;
    lc.set = set;
    lc.d = d;
    rc = link_checks_run(&lc);
    if (rc != 0)
        goto done;

    outdir = link_out_dir(o);
    if (fs_mkdirs(outdir) != 0) {
        link_diag(d, E_404, "cannot create output directory '%s'", outdir);
        rc = 2;
        goto done;
    }

    init_name = init_basename(plan);
    init_c = link_unit_path(o, init_name, ".c");
    init_obj = link_unit_path(o, init_name, ".o");
    init_src = link_init_source(set);
    if (!write_text(init_c, init_src)) {
        link_diag(d, E_404, "cannot write '%s'", init_c);
        rc = 2;
        goto done;
    }
    rc = compile_init(ctx, paths, d, init_c, init_obj);
    if (rc != 0) {
        remove(init_obj);
        goto done;
    }
    if (!(o && (o->keep_c || o->emit_c)))
        remove(init_c);

    rc = collect_inputs(ctx, plan, set, paths, init_obj, &in, d);
    if (rc != 0)
        goto done;
    rc = run_linker(ctx, paths, d, &in, out);

done:
    inputs_free(&in);
    free(init_name);
    free(init_c);
    free(init_obj);
    free(out);
    free(init_src);
    free(outdir);
    if (own_paths_used)
        paths_free(&own_paths);
    if (own_diags) {
        if (diags_count(d, SEV_ERROR) > 0)
            diags_print(d, o && o->json ? stdout : stderr, o && o->json);
        diags_free(d);
        srcmap_free(own_map);
    }
    return rc;
}
