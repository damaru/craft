#include <ctype.h>
#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "base/diag.h"
#include "base/codes.h"
#include "driver/ccdrv.h"
#include "sema/hir.h"

static const char *const fp_strict[] = {"-ffp-contract=off"};
static const char *const fp_contract[] = {"-ffp-contract=fast"};
static const char *const fp_reassoc[] = {"-ffp-contract=fast", "-fassociative-math",
                                         "-fno-signed-zeros", "-fno-trapping-math"};

const char *const *cc_fp_flags(const CcInfo *c, size_t *n) {
    *n = 0;
    if (!c)
        return NULL;
    if (c->fam == CC_GCC || c->fam == CC_CLANG) {
        *n = sizeof fp_strict / sizeof *fp_strict;
        return fp_strict;
    }
    return NULL;
}

static bool bad_flag(const char *s) {
    static const char *const bad[] = {
        "-ffast-math", "-Ofast", "-funsafe-math-optimizations",
        "-ffinite-math-only", "-fassociative-math", "/fp:fast"
    };

    for (size_t i = 0; i < sizeof bad / sizeof *bad; i++)
        if (strcmp(s, bad[i]) == 0)
            return true;
    return false;
}

const char *cc_refused(size_t argc, const char *const *argv) {
    for (size_t i = 0; i < argc; i++)
        if (argv[i] && bad_flag(argv[i]))
            return argv[i];
    return NULL;
}

static char *dupstr(const char *s) {
    size_t n = strlen(s) + 1;
    char *p = xmalloc(n);

    memcpy(p, s, n);
    return p;
}

static bool push(char ***v, size_t *n, size_t *cap, const char *s) {
    if (*n == *cap) {
        *cap = *cap ? *cap * 2 : 8;
        *v = xrealloc(*v, *cap * sizeof **v);
    }
    (*v)[(*n)++] = dupstr(s);
    return true;
}

static void vec_free(char **v, size_t n) {
    for (size_t i = 0; i < n; i++)
        free(v[i]);
    free(v);
}

static bool add_one(char ***v, size_t *n, size_t *cap, const char *s,
                    const char *src, Diags *d) {
    if (bad_flag(s)) {
        if (d)
            diag_add(d, SEV_ERROR, E_409, (Pos){0, 0},
                     "C compiler option '%s' from %s breaks IEEE 754 semantics", s, src);
        return false;
    }
    return push(v, n, cap, s);
}

static bool add_src(char ***v, size_t *n, size_t *cap,
                    const char *const *src, size_t nsrc, const char *label, Diags *d) {
    for (size_t i = 0; i < nsrc; i++)
        if (src[i] && !add_one(v, n, cap, src[i], label, d))
            return false;
    return true;
}

static bool add_env(char ***v, size_t *n, size_t *cap, const char *env, Diags *d) {
    const char *p = env;

    while (*p) {
        const char *start;
        size_t len;
        char *tok;
        bool ok;

        while (*p && isspace((unsigned char)*p))
            p++;
        if (!*p)
            break;
        start = p;
        while (*p && !isspace((unsigned char)*p))
            p++;
        len = (size_t)(p - start);
        tok = xmalloc(len + 1);
        memcpy(tok, start, len);
        tok[len] = 0;
        ok = add_one(v, n, cap, tok, "SAFEC_CFLAGS", d);
        free(tok);
        if (!ok)
            return false;
    }
    return true;
}

bool cc_options(const TargetCfg *c, const Options *o, char ***argv, size_t *n, Diags *d) {
    char **v = NULL;
    size_t nv = 0, cap = 0;
    const char *env;

    *argv = NULL;
    *n = 0;

    /* A release build defaults to -O2.  It is prepended so an explicit
       --cc-flag / SAFEC_CFLAGS / target cflags -O... still wins (the C
       compilers use the last -O option).  Strict FP flags are added by the
       caller and remain in force. */
    if (o && o->release)
        push(&v, &nv, &cap, "-O2");
    if (o && o->ncc_flags &&
        !add_src(&v, &nv, &cap, o->cc_flags, o->ncc_flags, "--cc-flag", d))
        goto bad;
    env = getenv("SAFEC_CFLAGS");
    if (env && *env && !add_env(&v, &nv, &cap, env, d))
        goto bad;
    if (c && c->ncflags &&
        !add_src(&v, &nv, &cap, (const char *const *)c->cflags, c->ncflags,
                 "target cflags", d))
        goto bad;

    *argv = v;
    *n = nv;
    return true;

bad:
    vec_free(v, nv);
    return false;
}

bool cc_fp_relaxed(const CcInfo *c, int fp_mode, const char *const **flags,
                   size_t *n, Diags *d) {
    static const size_t ncontract = sizeof fp_contract / sizeof *fp_contract;
    static const size_t nreassoc = sizeof fp_reassoc / sizeof *fp_reassoc;
    const char *fam = c && c->name ? c->name : "unknown";

    *flags = NULL;
    *n = 0;

    if (fp_mode == FPM_STRICT)
        return true;
    if (fp_mode != FPM_CONTRACT && fp_mode != FPM_REASSOC) {
        if (d)
            diag_add(d, SEV_ERROR, E_410, (Pos){0, 0},
                     "unsupported floating-point mode %d", fp_mode);
        return false;
    }

    switch (c ? c->fam : CC_UNKNOWN) {
    case CC_GCC:
    case CC_CLANG:
        if (fp_mode == FPM_CONTRACT) {
            *flags = fp_contract;
            *n = ncontract;
        } else {
            *flags = fp_reassoc;
            *n = nreassoc;
        }
        return true;
    case CC_MSVC:
        /* /fp:precise (the default) already contracts; only reassociation has no set. */
        if (fp_mode == FPM_CONTRACT)
            return true;
        break;
    case CC_UNKNOWN:
        break;
    }

    if (d)
        diag_add(d, SEV_ERROR, E_410, (Pos){0, 0},
                 "C compiler family '%s' has no relaxed floating-point flags for %s",
                 fam, fp_mode == FPM_REASSOC ? "reassoc" : "contract");
    return false;
}
