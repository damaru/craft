/* Running a build plan: compile each missing or stale unit through a fresh
   Session and `unit_compile`, then invoke the configured C compiler with
   `-c`.  Outputs live in the --out-dir layout; a relaxed unit's FILE.c is
   compiled with cc_fp_relaxed flags and its FILE.strict.c with the strict
   flags (Q203). */

#include "build.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/srcmap.h"
#include "driver/ccdrv.h"
#include "driver/paths.h"
#include "session.h"
#include "sema/fsutil.h"
#include "sema/hir.h"

/* M6c1's unit pipeline (unit_pipe.h).  The header is not present in this
   milestone slice, so the one entry point build_run needs is declared here;
   the unit's output object is opaque to this file. */
typedef struct UnitOut UnitOut;
extern int unit_compile(Session *s, FileId root, UnitOut *out);

typedef struct Argv {
    char **v;
    size_t n, cap;
} Argv;

static void arg_add(Argv *a, char *s) {
    if (a->n + 2 > a->cap) {
        a->cap = a->cap ? a->cap * 2 : 32;
        a->v = xrealloc(a->v, a->cap * sizeof *a->v);
    }
    a->v[a->n++] = s;
    a->v[a->n] = NULL;
}

char *build_out_dir(const Options *opt) {
    const char *d = NULL;

    if (opt) {
        if (opt->out_dir && *opt->out_dir)
            d = opt->out_dir;
        else if (opt->build_dir && *opt->build_dir)
            d = opt->build_dir;
    }
    if (!d)
        d = "sc-out";
    {
        size_t n = strlen(d) + 1;
        char *p = xmalloc(n);

        memcpy(p, d, n);
        return p;
    }
}

char *build_unit_path(const Options *opt, const char *unit_name, const char *ext) {
    char *dir = build_out_dir(opt);
    size_t dn = strlen(dir), un = unit_name ? strlen(unit_name) : 0;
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

void build_artifact_free(BuildArtifact *a) {
    if (!a)
        return;
    free(a->c_path);
    free(a->strict_c_path);
    free(a->obj_path);
    free(a->strict_obj_path);
    memset(a, 0, sizeof *a);
}

static const char *cc_path(const BuildRunCtx *ctx) {
    const char *cc = NULL;

    if (ctx && ctx->cc && ctx->cc->path && *ctx->cc->path)
        return ctx->cc->path;
    if (ctx && ctx->opt && ctx->opt->cc && *ctx->opt->cc)
        cc = ctx->opt->cc;
    if (!cc || !*cc)
        cc = getenv("SAFEC_CC");
    if (!cc || !*cc)
        cc = getenv("CC");
    return cc && *cc ? cc : "cc";
}

static void skip_trivia(const char *s, size_t n, size_t *ip) {
    size_t i = *ip;

    for (;;) {
        while (i < n && isspace((unsigned char)s[i]))
            i++;
        if (i + 1 < n && s[i] == '/' && s[i + 1] == '/') {
            i += 2;
            while (i < n && s[i] != '\n')
                i++;
            continue;
        }
        if (i + 1 < n && s[i] == '/' && s[i + 1] == '*') {
            i += 2;
            while (i + 1 < n && !(s[i] == '*' && s[i + 1] == '/'))
                i++;
            i = i + 1 < n ? i + 2 : n;
            continue;
        }
        break;
    }
    *ip = i;
}

static bool ident_char(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static bool take_word(const char *s, size_t n, size_t *ip, const char *word) {
    size_t i = *ip, wl = strlen(word);

    if (i + wl > n || memcmp(s + i, word, wl) != 0)
        return false;
    if (i + wl < n && ident_char(s[i + wl]))
        return false;
    *ip = i + wl;
    return true;
}

static bool take_char(const char *s, size_t n, size_t *ip, char c) {
    if (*ip >= n || s[*ip] != c)
        return false;
    (*ip)++;
    return true;
}

/* Read `pragma(fp(NAME));` items at the top of the file, the same mode
   M2 records on HirUnit.fp_mode.  Unknown or malformed leading syntax leaves
   the unit strict. */
static int source_fp_mode(const char *path) {
    size_t n = 0, i = 0;
    char *text;
    int mode = FPM_STRICT;

    if (!path)
        return mode;
    text = fs_read_all(path, &n);
    if (!text)
        return mode;
    skip_trivia(text, n, &i);
    while (i < n) {
        size_t save = i;
        size_t ws, we;

        if (!take_word(text, n, &i, "pragma"))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, '('))
            break;
        skip_trivia(text, n, &i);
        if (!take_word(text, n, &i, "fp"))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, '('))
            break;
        skip_trivia(text, n, &i);
        ws = i;
        while (i < n && ident_char(text[i]))
            i++;
        we = i;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ')'))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ')'))
            break;
        skip_trivia(text, n, &i);
        if (!take_char(text, n, &i, ';'))
            break;
        if (we - ws == 8 && memcmp(text + ws, "contract", 8) == 0)
            mode = FPM_CONTRACT;
        else if (we - ws == 7 && memcmp(text + ws, "reassoc", 7) == 0)
            mode = FPM_REASSOC;
        else if (we - ws == 6 && memcmp(text + ws, "strict", 6) == 0)
            mode = FPM_STRICT;
        else
            mode = FPM_STRICT;
        (void)save;
        skip_trivia(text, n, &i);
        break;
    }
    free(text);
    return mode;
}

static void free_flags(char **v, size_t n) {
    size_t i;

    for (i = 0; i < n; i++)
        free(v[i]);
    free(v);
}

static void add_temp_include(Argv *a, char **owned, size_t *nown,
                             const char *path, bool take_ownership) {
    if (!path || !fs_exists(path)) {
        if (take_ownership)
            free((void *)path);
        return;
    }
    if (take_ownership)
        owned[(*nown)++] = (char *)path;
    arg_add(a, (char *)"-I");
    arg_add(a, (char *)path);
}

int build_run_cc_file(const BuildRunCtx *ctx, const char *c_path,
                      const char *obj_path, int fp_mode) {
    Diags *d = ctx ? ctx->diags : NULL;
    SrcMap *own_map = NULL;
    bool own_diags = false;
    char **uf = NULL;
    size_t nuf = 0;
    const char *const *fp = NULL;
    size_t nfp = 0;
    Argv argv;
    CcRun r;
    int rc = 0, st;
    size_t i;
    char *tmp[8];
    size_t ntmp = 0;
    const char *cc;
    const Options *o = ctx ? ctx->opt : NULL;

    memset(&argv, 0, sizeof argv);
    memset(&r, 0, sizeof r);
    if (!ctx || !c_path || !obj_path)
        return 2;
    if (!d) {
        own_map = srcmap_new();
        d = diags_new(own_map);
        own_diags = true;
    }

    if (!cc_options(ctx->cfg, o, &uf, &nuf, d)) {
        rc = 2;
        goto done;
    }
    if (fp_mode == FPM_STRICT) {
        fp = cc_fp_flags(ctx->cc, &nfp);
    } else if (!cc_fp_relaxed(ctx->cc, fp_mode, &fp, &nfp, d)) {
        rc = 1;
        goto done;
    }

    cc = cc_path(ctx);
    arg_add(&argv, (char *)cc);
    arg_add(&argv, (char *)"-std=c99");
    arg_add(&argv, (char *)"-Wno-unknown-pragmas");
    if (o && o->strict_c) {
        arg_add(&argv, (char *)"-Wall");
        arg_add(&argv, (char *)"-Wextra");
        arg_add(&argv, (char *)"-pedantic");
        arg_add(&argv, (char *)"-Werror");
    }
    for (i = 0; i < nuf; i++)
        arg_add(&argv, uf[i]);
    if (o) {
        for (i = 0; i < o->nincdirs; i++) {
            arg_add(&argv, (char *)"-I");
            arg_add(&argv, (char *)o->incdirs[i]);
        }
    }
    if (ctx->paths && ctx->paths->rt_include)
        add_temp_include(&argv, tmp, &ntmp, ctx->paths->rt_include, false);
    if (ctx->paths && ctx->paths->root) {
        char *p;

        p = fs_join(ctx->paths->root, "runtime/thread/single");
        if (ntmp < sizeof tmp / sizeof tmp[0])
            add_temp_include(&argv, tmp, &ntmp, p, true);
        else
            free(p);
        p = fs_join(ctx->paths->root, "runtime/os/posix");
        if (ntmp < sizeof tmp / sizeof tmp[0])
            add_temp_include(&argv, tmp, &ntmp, p, true);
        else
            free(p);
        p = fs_join(ctx->paths->root, "runtime/os/stdc");
        if (ntmp < sizeof tmp / sizeof tmp[0])
            add_temp_include(&argv, tmp, &ntmp, p, true);
        else
            free(p);
    }
    for (i = 0; i < nfp; i++)
        if (fp && fp[i])
            arg_add(&argv, (char *)fp[i]);
    arg_add(&argv, (char *)"-c");
    arg_add(&argv, (char *)c_path);
    arg_add(&argv, (char *)"-o");
    arg_add(&argv, (char *)obj_path);

    st = cc_run(argv.v, &r);
    if (st == -1) {
        diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                 "cannot run C compiler '%s'", cc);
        rc = 2;
    } else if (st != 0) {
        DiagId id = diag_add(d, SEV_ERROR, E_405, (Pos){ 0, 0 },
                             "C compiler rejected '%s'", c_path);

        if (r.err && r.nerr)
            diag_note(d, id, (Pos){ 0, 0 }, "%s", r.err);
        else if (r.out && *r.out)
            diag_note(d, id, (Pos){ 0, 0 }, "%s", r.out);
        rc = 2;
    }

done:
    for (i = 0; i < ntmp; i++)
        free(tmp[i]);
    free(argv.v);
    free(r.out);
    free(r.err);
    free_flags(uf, nuf);
    if (own_diags) {
        if (diags_count(d, SEV_ERROR) > 0)
            diags_print(d, (o && o->json) ? stdout : stderr, o && o->json);
        diags_free(d);
        srcmap_free(own_map);
    }
    return rc;
}

int build_run_unit(const BuildRunCtx *ctx, const char *src_path,
                   const char *unit_name, BuildArtifact *out) {
    const Options *o = ctx ? ctx->opt : NULL;
    char *out_dir;
    char *c_path = NULL, *strict_c = NULL, *obj_path = NULL, *strict_obj = NULL;
    Options uopt;
    Session *us = NULL;
    FileId root = 0;
    UnitOut *uout = NULL;
    int rc = 0, fp_mode;
    const char *name;

    if (out)
        memset(out, 0, sizeof *out);
    if (!ctx || !o || !src_path)
        return 2;
    name = unit_name && *unit_name ? unit_name : "unit";
    out_dir = build_out_dir(o);
    if (fs_mkdirs(out_dir) != 0) {
        if (ctx->diags)
            diag_add(ctx->diags, SEV_ERROR, E_404, (Pos){ 0, 0 },
                     "cannot create output directory '%s'", out_dir);
        else
            fprintf(stderr, "safec: error: cannot create %s\n", out_dir);
        free(out_dir);
        return 2;
    }
    c_path = build_unit_path(o, name, ".c");
    strict_c = build_unit_path(o, name, ".strict.c");
    obj_path = build_unit_path(o, name, ".o");
    strict_obj = build_unit_path(o, name, ".strict.o");

    uopt = *o;
    uopt.files = &src_path;
    uopt.nfiles = 1;
    uopt.out_dir = out_dir;
    uopt.build_dir = out_dir;
    us = sess_new(&uopt);
    if (!sess_load(us, src_path, &root)) {
        rc = 2;
        goto done;
    }
    uout = xcalloc(1, 4096);
    fp_mode = source_fp_mode(src_path);
    rc = unit_compile(us, root, uout);
    free(uout);
    uout = NULL;
    if (us->diags)
        diags_print(us->diags, o->json ? stdout : stderr, o->json);
    if (rc != 0)
        goto done;
    if (o->emit_c || o->emit_only)
        goto keep;
    if (!fs_is_regular(c_path)) {
        if (ctx->diags)
            diag_add(ctx->diags, SEV_ERROR, E_405, (Pos){ 0, 0 },
                     "unit_compile did not write '%s'", c_path);
        rc = 2;
        goto done;
    }
    rc = build_run_cc_file(ctx, c_path, obj_path, fp_mode);
    if (rc == 0 && fp_mode != FPM_STRICT && fs_is_regular(strict_c))
        rc = build_run_cc_file(ctx, strict_c, strict_obj, FPM_STRICT);
    if (rc == 0 && !o->keep_c && !o->emit_c && !o->emit_only) {
        remove(c_path);
        if (fs_is_regular(strict_c))
            remove(strict_c);
    }

keep:
    if (out) {
        out->c_path = c_path;
        out->strict_c_path = strict_c;
        out->obj_path = obj_path;
        out->strict_obj_path = strict_obj;
        c_path = strict_c = obj_path = strict_obj = NULL;
    }

done:
    if (us)
        sess_free(us);
    free(c_path);
    free(strict_c);
    free(obj_path);
    free(strict_obj);
    free(out_dir);
    return rc;
}

int build_run_plan(const BuildRunCtx *ctx, const BuildPlan *plan) {
    size_t i, n;

    if (!ctx || !plan)
        return 2;
    n = build_plan_count(plan);
    for (i = 0; i < n; i++) {
        int state = build_plan_state(plan, i);
        const char *name = build_plan_name(plan, i);
        bool need = state == BUILD_UNIT_REBUILD;
        int rc;

        if (state == BUILD_UNIT_UNREBUILDABLE)
            return 1;
        if (!need && state == BUILD_UNIT_CURRENT) {
            char *op = build_unit_path(ctx->opt, name, ".o");

            if (!fs_is_regular(op))
                need = true;
            free(op);
        }
        if (!need)
            continue;
        if (!build_plan_has_source(plan, i))
            return 2;
        {
            const char *src = build_plan_source(plan, i);

            if (!src)
                return 2;
            rc = build_run_unit(ctx, src, name, NULL);
        }
        if (rc != 0)
            return rc;
    }
    return 0;
}
