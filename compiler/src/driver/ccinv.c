#include "ccinv.h"

#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "sema/fsutil.h"
#include "sema/hir.h"

typedef struct ArgVec {
    char **v;
    size_t n;
    size_t cap;
} ArgVec;

static char *dup_str(const char *s) {
    size_t n = strlen(s ? s : "") + 1;
    char *p = xmalloc(n);

    if (s)
        memcpy(p, s, n);
    else
        p[0] = '\0';
    return p;
}

static void vec_push(ArgVec *a, const char *s) {
    if (a->n + 2 > a->cap) {
        size_t cap = a->cap ? a->cap * 2 : 16;

        while (cap < a->n + 2)
            cap *= 2;
        a->v = xrealloc(a->v, cap * sizeof *a->v);
        a->cap = cap;
    }
    a->v[a->n++] = dup_str(s);
    a->v[a->n] = NULL;
}

static void vec_free(ArgVec *a) {
    size_t i;

    for (i = 0; i < a->n; i++)
        free(a->v[i]);
    free(a->v);
    a->v = NULL;
    a->n = 0;
    a->cap = 0;
}

static const char *cc_program(const Options *o, const CcInfo *cc) {
    const char *env = getenv("CC");

    if (o && o->cc && *o->cc)
        return o->cc;
    if (env && *env)
        return env;
    if (cc && cc->path && *cc->path)
        return cc->path;
    return "cc";
}

static void add_include(ArgVec *a, const char *dir) {
    size_t i;

    if (!dir || !*dir)
        return;
    for (i = 0; i + 1 < a->n; i++)
        if (strcmp(a->v[i], "-I") == 0 && strcmp(a->v[i + 1], dir) == 0)
            return;
    vec_push(a, "-I");
    vec_push(a, dir);
}

/* Add the directory holding a binding's craft_<area>_conf.h. A PATH binding
   names either the directory or a header file; a built-in binding is
   resolved under runtime/<area>/<name> when that directory exists. */
static void add_binding_include(ArgVec *a, const TargetCfg *cfg,
                                const Paths *paths, const char *area,
                                const char *slot, int kind) {
    char *cand;

    if (!paths)
        return;
    if (strcmp(area, "thread") == 0) {
        if (kind == BIND_NONE || !slot || !*slot || strcmp(slot, "none") == 0) {
            char *pa = paths_rt_archive(paths, "thread", "posix");

            slot = (pa && (kind != BIND_NONE || !cfg)) ? "posix" : "single";
            free(pa);
        }
    } else if (!cfg || kind == BIND_NONE || (slot && strcmp(slot, "none") == 0)) {
        return;
    } else if (!slot || !*slot) {
        /* A built-in binding selected without a PATH: include the reference
           binding's configuration directory (target_caps.c and link_run.c use
           the same defaults). */
        if (strcmp(area, "os") == 0)
            slot = "posix";
        else if (strcmp(area, "gc") == 0)
            slot = "boehm";
        else
            return;
    }
    if (strchr(slot, '/')) {
        if (fs_is_regular(slot)) {
            cand = fs_dirname(slot);
            add_include(a, cand);
            free(cand);
        } else if (fs_exists(slot)) {
            add_include(a, slot);
        }
        return;
    }
    if (!paths->root)
        return;
    {
        size_t len = strlen("runtime/") + strlen(area) + 1 + strlen(slot) + 1;
        char *rel = xmalloc(len);

        snprintf(rel, len, "runtime/%s/%s", area, slot);
        cand = fs_join(paths->root, rel);
        if (fs_exists(cand))
            add_include(a, cand);
        free(cand);
        free(rel);
    }
}

static void add_common_flags(ArgVec *a, const Options *o, const TargetCfg *cfg,
                             const CcInfo *cc, const Paths *paths, int fp_mode,
                             bool is_compile, Diags *d, bool *ok) {
    static const char *const warnings[] = {
        "-Wall", "-Wextra", "-pedantic", "-Werror"
    };
    const char *const *fp = NULL;
    size_t nfp = 0, i;
    char **opts = NULL;
    size_t nopts = 0;

    vec_push(a, cc_program(o, cc));
    vec_push(a, "-std=c99");
    /* The emitted C carries #pragma STDC FP_CONTRACT OFF (Q72); GCC warns
       about it as an unknown pragma, which -Werror would turn into an error. */
    vec_push(a, "-Wno-unknown-pragmas");
    if (o && o->strict_c) {
        for (i = 0; i < sizeof warnings / sizeof warnings[0]; i++)
            vec_push(a, warnings[i]);
        if (cc && cc->fam == CC_CLANG) {
            vec_push(a, "-Wno-format-security");
            vec_push(a, "-Wno-unused-const-variable");
            vec_push(a, "-Wno-parentheses-equality");
        }
    }
    /* vector_size vectors wider than the base ABI are a documented extension;
       the psABI note is not a defect in the generated C. */
    if (cfg && cfg->simd == SIMD_VECTOR_SIZE &&
        cc && (cc->fam == CC_GCC || cc->fam == CC_CLANG))
        vec_push(a, "-Wno-psabi");

    if (fp_mode == FPM_STRICT) {
        fp = cc_fp_flags(cc, &nfp);
    } else if (is_compile) {
        if (!cc_fp_relaxed(cc, fp_mode, &fp, &nfp, d)) {
            *ok = false;
            return;
        }
    }
    for (i = 0; i < nfp; i++)
        if (fp && fp[i])
            vec_push(a, fp[i]);

    if (o) {
        for (i = 0; i < (size_t)o->nincdirs; i++)
            add_include(a, o->incdirs ? o->incdirs[i] : NULL);
    }
    if (paths) {
        add_include(a, paths->rt_include);
        add_binding_include(a, cfg, paths, "gc",
                            cfg ? cfg->binding_path[0] : NULL,
                            cfg ? cfg->gc_binding : BIND_NONE);
        add_binding_include(a, cfg, paths, "thread",
                            cfg ? cfg->binding_path[1] : NULL,
                            cfg ? cfg->thread_binding : BIND_NONE);
        add_binding_include(a, cfg, paths, "os",
                            cfg ? cfg->binding_path[2] : NULL,
                            cfg ? cfg->os_binding : BIND_NONE);
        add_binding_include(a, cfg, paths, "math",
                            cfg ? cfg->binding_path[3] : NULL,
                            cfg ? cfg->math_binding : BIND_NONE);
    }

    if (!cc_options(cfg, o, &opts, &nopts, d)) {
        *ok = false;
        return;
    }
    for (i = 0; i < nopts; i++)
        vec_push(a, opts[i]);
    for (i = 0; i < nopts; i++)
        free(opts[i]);
    free(opts);
}

static bool add_checked_arg(ArgVec *a, const char *s, const char *source,
                            Diags *d) {
    if (s && cc_refused(1, &s)) {
        if (d)
            diag_add(d, SEV_ERROR, E_409, (Pos){ 0, 0 },
                     "C compiler option '%s' from %s breaks IEEE 754 semantics",
                     s, source);
        return false;
    }
    if (s)
        vec_push(a, s);
    return true;
}

bool cc_inv_compile(const Options *o, const TargetCfg *cfg, const CcInfo *cc,
                    const Paths *paths, const char *c_file, const char *obj_file,
                    int fp_mode, CcInv *out, Diags *d) {
    ArgVec a = { 0 };
    bool ok = true;

    if (!out || !c_file || !obj_file)
        return false;
    memset(out, 0, sizeof *out);

    add_common_flags(&a, o, cfg, cc, paths, fp_mode, true, d, &ok);
    if (ok) {
        vec_push(&a, "-c");
        if (strcmp(c_file, "-") == 0) {
            vec_push(&a, "-x");
            vec_push(&a, "c");
            vec_push(&a, "-");
        } else {
            vec_push(&a, c_file);
        }
        vec_push(&a, "-o");
        vec_push(&a, obj_file);
    }
    if (!ok) {
        vec_free(&a);
        return false;
    }
    out->argv = a.v;
    out->argc = a.n;
    return true;
}

bool cc_inv_link(const Options *o, const TargetCfg *cfg, const CcInfo *cc,
                 const Paths *paths, const char *const *inputs, size_t ninputs,
                 const char *out_file, CcInv *out, Diags *d) {
    ArgVec a = { 0 };
    bool ok = true;
    size_t i;

    if (!out || !out_file)
        return false;
    memset(out, 0, sizeof *out);

    add_common_flags(&a, o, cfg, cc, paths, FPM_STRICT, false, d, &ok);
    if (!ok) {
        vec_free(&a);
        return false;
    }
    for (i = 0; i < ninputs && inputs; i++)
        if (inputs[i])
            vec_push(&a, inputs[i]);
    for (i = 0; i < ninputs && inputs; i++) {
        if (inputs[i] && (strstr(inputs[i], "libsc_thread_posix.a") ||
                          strstr(inputs[i], "libsc_thread_c11.a"))) {
            vec_push(&a, "-lpthread");
            break;
        }
    }
    for (i = 0; i < ninputs && inputs; i++) {
        if (inputs[i] && strstr(inputs[i], "libsc_gc_boehm.a")) {
            vec_push(&a, "-lgc");
            break;
        }
    }
    for (i = 0; i < ninputs && inputs; i++) {
        if (inputs[i] && strstr(inputs[i], "libsc_math_system.a")) {
            vec_push(&a, "-lm");
            break;
        }
    }

    if (cfg) {
        for (i = 0; i < cfg->nlink; i++)
            if (cfg->link && cfg->link[i]) {
                if (!add_checked_arg(&a, cfg->link[i], "target link", d)) {
                    ok = false;
                    break;
                }
            }
    }
    if (ok && o) {
        for (i = 0; i < o->nld_flags; i++)
            if (o->ld_flags && o->ld_flags[i]) {
                if (!add_checked_arg(&a, o->ld_flags[i], "--ld-flag", d)) {
                    ok = false;
                    break;
                }
            }
    }
    if (!ok) {
        vec_free(&a);
        return false;
    }
    vec_push(&a, "-o");
    vec_push(&a, out_file);
    out->argv = a.v;
    out->argc = a.n;
    return true;
}

void cc_inv_free(CcInv *inv) {
    size_t i;

    if (!inv)
        return;
    for (i = 0; i < inv->argc; i++)
        free(inv->argv ? inv->argv[i] : NULL);
    free(inv->argv);
    inv->argv = NULL;
    inv->argc = 0;
}
