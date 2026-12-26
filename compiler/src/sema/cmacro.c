/* Object-like macro translation by Q67 (cdecl.h, sema f10).

   spec/language.md §3.3, Q67: after the header is preprocessed, each
   object-like macro the header defines is translated by the form of its full
   expansion:

     an integer constant expression (C99 6.6) `const NAME: T = v;`
     a single string literal `const NAME: str(static) = "...";`
     a floating constant or float constant `const NAME: T = v;` (T f32/f64)
     expression of floating constants
     anything else (a function-like macro, a not translated: recorded in the
     run-time value, a type, `long double`) untranslated list with the reason

   The integer value and its C type come from the reader: cdecl_ice.c evaluates
   the expression with the target's C semantics, and the type is read from the
   literal's suffix and magnitude (C99 6.4.4.1), a cast in the expression, or
   the value's signedness and the target's widths. A translated integer macro
   is a compile-time constant: it carries its CtVal directly.

   A float macro becomes a float constant *expression* (an HX_FLOAT / HX_BINARY
   / HX_UNARY tree over the expansion's literals) and no folded value: Q119
   folds it with ct_fold_float when the constant is used, so the one folding
   rule is the one in fold_float.c. (Q46: a float never enters the
   interpreter.)

   Deliberately not here: the header's declaration translation (cmap_decls.c),
   the preprocessor runs (cinc_pp.c) and the partition of names the prelude
   reserves (cinclude.c). */

#include "cinclude_int.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ct/value.h"
#include "prelude.h"
#include "sema.h"

/* --------------------------------------------------------- token helpers */

/* Drops matching outer parentheses. */
static const CTok *strip_parens(const CTok *t, uint32_t *n) {
    while (*n >= 2 && ctok_is(&t[0], "(") && ctok_is(&t[*n - 1], ")")) {
        int depth = 0;
        bool wraps = true;

        for (uint32_t i = 0; i < *n; i++) {
            if (ctok_is(&t[i], "("))
                depth++;
            else if (ctok_is(&t[i], ")")) {
                depth--;
                if (depth == 0 && i != *n - 1) {
                    wraps = false;
                    break;
                }
            }
        }
        if (!wraps)
            break;
        t++;
        *n -= 2;
    }
    return t;
}

/* ------------------------------------------------------- integer macros */

static bool int_fits(uint64_t v, int bits, bool sgn) {
    if (bits <= 0)
        bits = 64;
    if (sgn) {
        if (bits >= 64)
            return v <= (uint64_t)INT64_MAX;
        return v <= ((1ull << (bits - 1)) - 1ull);
    }
    if (bits >= 64)
        return true;
    return v <= ((1ull << bits) - 1ull);
}

/* C99 6.4.4.1: the type of an integer constant from its suffix and value. */
static const char *literal_prim(const TargetCfg *cfg, const CTok *t) {
    static const char *const dec_plain[] = { "c_int", "c_long", "c_longlong", NULL };
    static const char *const hex_plain[] = { "c_int", "c_uint", "c_long", "c_ulong",
                                             "c_longlong", "c_ulonglong", NULL };
    static const char *const dec_u[] = { "c_uint", "c_ulong", "c_ulonglong", NULL };
    static const char *const dec_l[] = { "c_long", "c_longlong", NULL };
    static const char *const hex_l[] = { "c_long", "c_ulong", "c_longlong", "c_ulonglong", NULL };
    static const char *const dec_ul[] = { "c_ulong", "c_ulonglong", NULL };
    static const char *const dec_ll[] = { "c_longlong", NULL };
    static const char *const hex_ll[] = { "c_longlong", "c_ulonglong", NULL };
    static const char *const dec_ull[] = { "c_ulonglong", NULL };
    bool u = (t->flags & CTF_UNSIGNED) != 0;
    bool l = (t->flags & CTF_LONG) != 0;
    bool ll = (t->flags & CTF_LLONG) != 0;
    bool hex = t->n >= 2 && t->p[0] == '0' &&
               (t->p[1] == 'x' || t->p[1] == 'X' || t->p[1] == 'b' || t->p[1] == 'B');
    const char *const *cand;

    if (u && ll)
        cand = dec_ull;
    else if (u && l)
        cand = dec_ul;
    else if (u)
        cand = dec_u;
    else if (ll)
        cand = hex ? hex_ll : dec_ll;
    else if (l)
        cand = hex ? hex_l : dec_l;
    else
        cand = hex ? hex_plain : dec_plain;
    for (uint32_t i = 0; cand[i]; i++) {
        int bits = 32;
        bool sgn = true;

        (void)cinc_prim_width(cfg, cand[i], &bits, &sgn);
        if (int_fits(t->ival, bits, sgn))
            return cand[i];
    }
    return "c_ulonglong";
}

/* A cast to a C integer type inside the expression: `(unsigned int)`,
   `(uint32_t)`, `(long long)`. The first one names the expression's type;
   a cast to anything else (a pointer, a float) does not. */
static const char *cast_prim(const TargetCfg *cfg, const CTok *t, uint32_t n) {
    for (uint32_t i = 0; i + 2 < n; i++) {
        uint32_t j = i + 1;
        bool uns = false, sg = false, sh = false, lg = false, llg = false, ch = false, it = false;
        bool ok = true;

        (void)cfg;
        if (!ctok_is(&t[i], "("))
            continue;
        while (j < n && !ctok_is(&t[j], ")")) {
            const CTok *w = &t[j];

            if (ctok_is(w, "unsigned") || ctok_is(w, "__unsigned__"))
                uns = true;
            else if (ctok_is(w, "signed") || ctok_is(w, "__signed__") || ctok_is(w, "__signed"))
                sg = true;
            else if (ctok_is(w, "short"))
                sh = true;
            else if (ctok_is(w, "long")) {
                if (lg || llg)
                    llg = true;
                else
                    lg = true;
            }
            else if (ctok_is(w, "int"))
                it = true;
            else if (ctok_is(w, "char"))
                ch = true;
            else if (ctok_is(w, "const") || ctok_is(w, "volatile") || ctok_is(w, "restrict"))
                ;                       /* qualifiers do not change the type */
            else if (w->kind == CTK_IDENT && !uns && !sg && !sh && !lg && !llg && !ch && !it) {
                char name[64];
                const char *sc;

                if (w->n >= sizeof name)
                    break;
                memcpy(name, w->p, w->n);
                name[w->n] = 0;
                sc = cmap_stdint_name(name);
                if (sc && j + 1 < n && ctok_is(&t[j + 1], ")"))
                    return sc;          /* the stdint table's strings are static */
                ok = false;
                break;
            } else {
                ok = false;
                break;
            }
            j++;
        }
        if (!ok || j >= n || !ctok_is(&t[j], ")"))
            continue;
        if (ch)
            return uns ? "c_uchar" : "c_char";
        if (sh)
            return uns ? "c_ushort" : "c_short";
        if (llg)
            return uns ? "c_ulonglong" : "c_longlong";
        if (lg)
            return uns ? "c_ulong" : "c_long";
        if (it || sg || uns)
            return uns ? "c_uint" : "c_int";
    }
    return NULL;
}

static bool signed_fits(int64_t v, int bits) {
    if (bits <= 0 || bits >= 64)
        return true;
    return v >= -(1ll << (bits - 1)) && v <= (1ll << (bits - 1)) - 1;
}

static const char *fallback_prim(const TargetCfg *cfg, int64_t v, bool uns) {
    int ib = 32, lb = 64, llb = 64;
    bool sgn = true;

    (void)cinc_prim_width(cfg, "c_int", &ib, &sgn);
    (void)cinc_prim_width(cfg, "c_long", &lb, &sgn);
    (void)cinc_prim_width(cfg, "c_longlong", &llb, &sgn);
    if (!uns) {
        if (signed_fits(v, ib))
            return "c_int";
        if (signed_fits(v, lb))
            return "c_long";
        return "c_longlong";
    }
    if (int_fits((uint64_t)v, ib, false))
        return "c_uint";
    if (int_fits((uint64_t)v, lb, false))
        return "c_ulong";
    return "c_ulonglong";
}

static int64_t mask_value(int64_t v, int bits, bool sgn) {
    uint64_t mask, u;

    if (bits <= 0 || bits >= 64)
        return v;
    mask = (1ull << bits) - 1ull;
    u = (uint64_t)v & mask;
    if (sgn && (u & (1ull << (bits - 1))))
        return (int64_t)(u | ~mask);
    return (int64_t)u;
}

static HirDef *int_const(Sema *s, const TargetCfg *cfg, Sym name, const CTok *t, uint32_t n,
                         int64_t v, bool uns, Pos at) {
    const char *prim;
    int bits = 32;
    bool sgn = true;
    HirDef *d;

    t = strip_parens(t, &n);
    if (n == 1 && t[0].kind == CTK_INT)
        prim = literal_prim(cfg, &t[0]);
    else if (n == 1 && t[0].kind == CTK_CHAR)
        prim = "c_int";
    else {
        const char *cast = cast_prim(cfg, t, n);

        prim = cast ? cast : fallback_prim(cfg, v, uns);
    }
    (void)cinc_prim_width(cfg, prim, &bits, &sgn);
    v = mask_value(v, bits, sgn);
    d = hdef_new(s, DK_CONST, name, at, NULL);
    d->flags |= DF_FOREIGN | DF_CINCLUDE;
    d->as.cnst.ty = cinc_prim_ty(s, prim);
    d->as.cnst.init = cinc_int_expr(s, v, at);
    d->as.cnst.cval = cinc_int_cval(s, v, bits, sgn);
    return d;
}

/* -------------------------------------------------------- string macros */

static HirDef *string_const(Sema *s, Sym name, const CTok *t, uint32_t n, Pos at) {
    size_t total = 0, off = 0;
    char *buf;
    HirDef *d, *strd;
    HirTy *ty;
    HirExpr *e;
    CtVal *v;

    for (uint32_t i = 0; i < n; i++)
        total += t[i].slen;
    buf = arena_alloc(s->arena, total + 1);
    for (uint32_t i = 0; i < n; i++) {
        if (t[i].slen)
            memcpy(buf + off, t[i].sval, t[i].slen);
        off += t[i].slen;
    }
    buf[total] = 0;

    strd = prelude_prim(s, intern(s->in, "str", 3));
    ty = hty_new(s, HT_NAME, at);
    ty->def = strd;
    ty->args.v = arena_alloc(s->arena, sizeof *ty->args.v);
    ty->args.n = 1;
    ty->args.v[0] = hty_new(s, HT_LIFE, at);        /* def NULL: `static` */

    e = hexpr_new(s, HX_STR, at);
    e->lit.u.s.p = (const uint8_t *)(const void *)buf;
    e->lit.u.s.n = total;

    v = arena_alloc(s->arena, sizeof *v);
    v->k = CV_STR;
    v->as.s.p = buf;
    v->as.s.n = total;

    d = hdef_new(s, DK_CONST, name, at, NULL);
    d->flags |= DF_FOREIGN | DF_CINCLUDE;
    d->as.cnst.ty = ty;
    d->as.cnst.init = e;
    d->as.cnst.cval = v;
    return d;
}

/* --------------------------------------------------------- float macros */

typedef struct FP {
    Sema *s;
    const CTok *t;
    uint32_t n, i;
    Pos at;
    bool bad;
    bool saw_f, saw_d, saw_l;    /* a float literal suffix seen: f/F, none, l/L */
} FP;

static HirExpr *fp_expr(FP *p);

static HirExpr *fp_float_node(FP *p, const char *text) {
    HirExpr *e = hexpr_new(p->s, HX_FLOAT, p->at);
    size_t len = strlen(text);

    e->lit.u.f.text = arena_strndup(p->s->arena, text, len);
    return e;
}

static HirExpr *fp_primary(FP *p) {
    const CTok *t;

    if (p->i >= p->n) {
        p->bad = true;
        return NULL;
    }
    t = &p->t[p->i];
    if (ctok_is(t, "(")) {
        HirExpr *e;

        p->i++;
        e = fp_expr(p);
        if (p->i >= p->n || !ctok_is(&p->t[p->i], ")")) {
            p->bad = true;
            return e;
        }
        p->i++;
        return e;
    }
    if (t->kind == CTK_FLOAT) {
        char buf[128];
        size_t m = t->n;
        char last;

        if (m == 0 || m >= sizeof buf) {
            p->bad = true;
            return NULL;
        }
        memcpy(buf, t->p, m);
        buf[m] = 0;
        last = buf[m - 1];
        if (last == 'f' || last == 'F') {
            buf[m - 1] = 0;
            p->saw_f = true;
        } else if (last == 'l' || last == 'L') {
            buf[m - 1] = 0;
            p->saw_l = true;
        } else {
            p->saw_d = true;
        }
        p->i++;
        return fp_float_node(p, buf);
    }
    if (t->kind == CTK_INT) {
        char buf[64];

        snprintf(buf, sizeof buf, "%llu", (unsigned long long)t->ival);
        p->saw_d = true;             /* an integer operand takes the double type */
        p->i++;
        return fp_float_node(p, buf);
    }
    p->bad = true;
    return NULL;
}

static HirExpr *fp_unary(FP *p) {
    if (p->i < p->n && ctok_is(&p->t[p->i], "+")) {
        p->i++;
        return fp_unary(p);
    }
    if (p->i < p->n && ctok_is(&p->t[p->i], "-")) {
        HirExpr *a, *e;

        p->i++;
        a = fp_unary(p);
        if (!a) {
            p->bad = true;
            return NULL;
        }
        e = hexpr_new(p->s, HX_UNARY, p->at);
        e->op = UN_NEG;
        e->a = a;
        return e;
    }
    return fp_primary(p);
}

static HirExpr *fp_prod(FP *p) {
    HirExpr *l = fp_unary(p);

    while (!p->bad && l && p->i < p->n &&
           (ctok_is(&p->t[p->i], "*") || ctok_is(&p->t[p->i], "/"))) {
        bool mul = ctok_is(&p->t[p->i], "*");
        HirExpr *r, *e;

        p->i++;
        r = fp_unary(p);
        if (!r) {
            p->bad = true;
            return NULL;
        }
        e = hexpr_new(p->s, HX_BINARY, p->at);
        e->op = mul ? BIN_MUL : BIN_DIV;
        e->a = l;
        e->b = r;
        l = e;
    }
    return l;
}

static HirExpr *fp_sum(FP *p) {
    HirExpr *l = fp_prod(p);

    while (!p->bad && l && p->i < p->n &&
           (ctok_is(&p->t[p->i], "+") || ctok_is(&p->t[p->i], "-"))) {
        bool add = ctok_is(&p->t[p->i], "+");
        HirExpr *r, *e;

        p->i++;
        r = fp_prod(p);
        if (!r) {
            p->bad = true;
            return NULL;
        }
        e = hexpr_new(p->s, HX_BINARY, p->at);
        e->op = add ? BIN_ADD : BIN_SUB;
        e->a = l;
        e->b = r;
        l = e;
    }
    return l;
}

static HirExpr *fp_expr(FP *p) { return fp_sum(p); }

static HirDef *float_const(Sema *s, Sym name, const CTok *t, uint32_t n, Pos at,
                           const char **why) {
    FP p;
    HirExpr *e;
    const char *prim;
    HirDef *d;

    memset(&p, 0, sizeof p);
    p.s = s;
    p.t = t;
    p.n = n;
    p.at = at;
    e = fp_expr(&p);
    if (!e || p.bad || p.i != p.n) {
        *why = "the expansion is not an integer, string or float constant expression (Q67)";
        return NULL;
    }
    if (p.saw_l) {
        *why = "a long double constant has no Craft type (Q67)";
        return NULL;
    }
    if (!p.saw_f && !p.saw_d) {
        *why = "the expansion is not an integer, string or float constant expression (Q67)";
        return NULL;
    }
    prim = (p.saw_f && !p.saw_d) ? "f32" : "f64";
    d = hdef_new(s, DK_CONST, name, at, NULL);
    d->flags |= DF_FOREIGN | DF_CINCLUDE;
    d->as.cnst.ty = cinc_prim_ty(s, prim);
    d->as.cnst.init = e;
    d->as.cnst.cval = NULL;               /* Q119: folded by ct_fold_float when used */
    return d;
}

/* ------------------------------------------- function-like forwarding macros */

/* A function-like macro that forwards to a declared foreign function with
   fixed version/configuration arguments is exposed as a foreign function with
   the macro's own parameter list and the forwarded function's parameter and
   result types (the constants the macro inserts stay in the C expansion).
   Anything else is refused, keeping Q67's rule that a function-like macro has
   no general the language translation. */

static HirDef *find_foreign_fn(HirDefs *out, Sym name) {
    for (uint32_t i = 0; out && i < out->n; i++)
        if (out->v[i] && out->v[i]->kind == DK_FOREIGN_FN && out->v[i]->name == name)
            return out->v[i];
    return NULL;
}

static bool tok_text_eq(const CTok *t, const char *s) {
    size_t n = strlen(s);

    return t && t->kind == CTK_IDENT && t->n == n && memcmp(t->p, s, n) == 0;
}

static int param_index_of(const CMacro *m, const CTok *t) {
    for (uint32_t i = 0; i < m->nparams; i++) {
        if (!m->params || !m->params[i])
            continue;
        if (tok_text_eq(t, m->params[i]))
            return (int)i;
    }
    return -1;
}

static bool has_param_token(const CMacro *m, const CTok *t, uint32_t n) {
    for (uint32_t i = 0; i < n; i++)
        if (param_index_of(m, &t[i]) >= 0)
            return true;
    return false;
}

/* Removes redundant outer parentheses from a token slice, returning the
   possibly advanced pointer and updating *n. */
static const CTok *slice_strip_parens(const CTok *t, uint32_t *n) {
    while (*n >= 2 && ctok_is(&t[0], "(") && ctok_is(&t[*n - 1], ")")) {
        int depth = 0;
        bool wraps = true;

        for (uint32_t i = 0; i < *n; i++) {
            if (ctok_is(&t[i], "("))
                depth++;
            else if (ctok_is(&t[i], ")")) {
                depth--;
                if (depth == 0 && i != *n - 1) {
                    wraps = false;
                    break;
                }
            }
        }
        if (!wraps)
            break;
        t++;
        *n -= 2;
    }
    return t;
}

static HirDef *forward_macro(Sema *s, const CMacro *m, Arena *ar, HirDefs *out, Pos at) {
    uint32_t nt = 0;
    const CTok *t, *a;
    uint32_t n, i, close = UINT32_MAX;
    Sym callee;
    HirDef *uf;
    uint32_t *arg_start = NULL, *arg_len = NULL;
    uint32_t nargs = 0, capargs = 0;
    int *arg_param = NULL, *param_use = NULL;
    uint32_t nup;
    HirDef *fn;
    int depth = 0;

    if (!m->body || !*m->body)
        return NULL;
    for (uint32_t p = 0; p < m->nparams; p++)
        if (!m->params || !m->params[p] || strcmp(m->params[p], "...") == 0)
            return NULL;
    t = clex_run(ar, m->body, strlen(m->body), "macro", &nt);
    n = nt;
    t = slice_strip_parens(t, &n);
    if (n < 3 || t[0].kind != CTK_IDENT || !ctok_is(&t[1], "("))
        return NULL;
    callee = intern(s->in, t[0].p, t[0].n);
    if (!callee)
        return NULL;
    uf = find_foreign_fn(out, callee);
    if (!uf || !uf->as.fn.ret)
        return NULL;
    if (uf->ast && (uf->ast->flags & NF_VARIADIC))
        return NULL;
    /* The body must be exactly one call `callee(...)`. */
    for (i = 1; i < n; i++) {
        if (ctok_is(&t[i], "("))
            depth++;
        else if (ctok_is(&t[i], ")")) {
            depth--;
            if (depth == 0) {
                close = i;
                break;
            }
        }
    }
    if (close != n - 1)
        return NULL;
    /* Split the call arguments at top-level commas. */
    if (close > 2) {
        uint32_t start = 2;

        depth = 0;
        for (i = 2; i <= close; i++) {
            bool sep = i == close || (depth == 0 && ctok_is(&t[i], ","));

            if (i < close && ctok_is(&t[i], "("))
                depth++;
            else if (i < close && ctok_is(&t[i], ")"))
                depth--;
            if (!sep)
                continue;
            if (nargs == capargs) {
                capargs = capargs ? capargs * 2 : 8;
                arg_start = xrealloc(arg_start, capargs * sizeof *arg_start);
                arg_len = xrealloc(arg_len, capargs * sizeof *arg_len);
            }
            arg_start[nargs] = start;
            arg_len[nargs] = i - start;
            nargs++;
            start = i + 1;
        }
    }
    nup = uf->as.fn.params.n;
    if (nargs != nup) {
        free(arg_start);
        free(arg_len);
        return NULL;
    }
    arg_param = xcalloc(nargs ? nargs : 1, sizeof *arg_param);
    param_use = xcalloc(m->nparams ? m->nparams : 1, sizeof *param_use);
    for (i = 0; i < nargs; i++)
        arg_param[i] = -1;
    for (i = 0; i < m->nparams; i++)
        param_use[i] = -1;
    for (i = 0; i < nargs; i++) {
        uint32_t al = arg_len[i];
        int pi;

        a = slice_strip_parens(&t[arg_start[i]], &al);
        pi = al == 1 && a[0].kind == CTK_IDENT ? param_index_of(m, &a[0]) : -1;
        if (pi >= 0) {
            if (param_use[pi] != -1) {      /* one parameter used twice */
                free(arg_start); free(arg_len);
                free(arg_param); free(param_use);
                return NULL;
            }
            arg_param[i] = pi;
            param_use[pi] = (int)i;
            continue;
        }
        /* A non-parameter argument is a constant the macro inserts (a
           version number or similar); it must not mention a parameter. */
        if (has_param_token(m, &t[arg_start[i]], arg_len[i])) {
            free(arg_start); free(arg_len);
            free(arg_param); free(param_use);
            return NULL;
        }
    }
    for (i = 0; i < m->nparams; i++) {
        if (param_use[i] < 0) {
            free(arg_start); free(arg_len);
            free(arg_param); free(param_use);
            return NULL;
        }
    }
    fn = hdef_new(s, DK_FOREIGN_FN, m->name, at, NULL);
    fn->flags |= DF_FOREIGN | DF_CINCLUDE | DF_UNSAFE;
    fn->as.fn.cname = arena_strndup(s->arena, m->text, m->text_len);
    fn->as.fn.ret = uf->as.fn.ret;
    if (m->nparams) {
        fn->as.fn.params.v = arena_alloc(s->arena, m->nparams * sizeof *fn->as.fn.params.v);
        fn->as.fn.params.n = m->nparams;
        for (i = 0; i < m->nparams; i++) {
            uint32_t k = (uint32_t)param_use[i];
            const HirDef *up = uf->as.fn.params.v[k];
            HirDef *pd = hdef_new(s, DK_PARAM,
                                   intern(s->in, m->params[i], strlen(m->params[i])),
                                   at, NULL);

            pd->parent = fn;
            pd->as.local.ty = up ? up->as.local.ty : NULL;
            fn->as.fn.params.v[i] = pd;
        }
    }
    free(arg_start);
    free(arg_len);
    free(arg_param);
    free(param_use);
    return fn;
}

/* ---------------------------------------------------------------- entry */

static void hdefs_buf_push(HirDef ***buf, uint32_t *n, uint32_t *cap, HirDef *d) {
    if (*n == *cap) {
        uint32_t nc = *cap ? *cap * 2 : 64;

        *buf = xrealloc(*buf, (size_t)nc * sizeof **buf);
        *cap = nc;
    }
    (*buf)[(*n)++] = d;
}

int cmacro_translate(Sema *s, const TargetCfg *cfg, const CMacroSet *set, Arena *ar,
                     const CICEEnv *ice, const char *hdr, HirDefs *out,
                     CIncUntrSet *untr, Pos at) {
    HirDef **buf = NULL;
    uint32_t bn = 0, bcap = 0;
    uint32_t init_n;

    if (!s || !set || !out)
        return 1;
    init_n = out->n;
    if (init_n) {
        bcap = init_n + 64;
        buf = xmalloc((size_t)bcap * sizeof *buf);
        memcpy(buf, out->v, (size_t)init_n * sizeof *buf);
        bn = init_n;
    }
    for (uint32_t k = 0; k < set->n; k++) {
        const CMacro *m = &set->v[k];
        const CTok *toks;
        uint32_t nt = 0;
        const CTok *inner;
        uint32_t nin = 0;
        int64_t v = 0;
        bool uns = false;
        HirDef *d = NULL;
        const char *why = NULL;

        if (m->function_like) {
            HirDef *fm = forward_macro(s, m, ar, out, at);

            if (!fm) {
                cinc_untr_add(s, untr, m->name, "macro", hdr,
                              "a function-like macro is not translated (Q67)", 0);
                continue;
            }
            if (find_foreign_fn(out, fm->name)) {
                cinc_untr_add(s, untr, m->name, "macro", hdr,
                              "a function-like macro is not translated (Q67)", 0);
                continue;
            }
            hdefs_buf_push(&buf, &bn, &bcap, fm);
            out->v = buf;
            out->n = bn;
            continue;
        }
        if (!m->expanded) {
            cinc_untr_add(s, untr, m->name, "macro", hdr,
                          "the macro has no full expansion (Q67)", 0);
            continue;
        }
        if (!*m->expanded) {
            cinc_untr_add(s, untr, m->name, "macro", hdr,
                          "an empty macro has no value to translate (Q67)", 0);
            continue;
        }
        toks = clex_run(ar, m->expanded, strlen(m->expanded), hdr ? hdr : "macro", &nt);
        if (nt == 0) {
            cinc_untr_add(s, untr, m->name, "macro", hdr,
                          "an empty macro has no value to translate (Q67)", 0);
            continue;
        }
        nin = nt;
        inner = strip_parens(toks, &nin);
        if (cice_eval(inner, nin, ice, &v, &uns) == CICE_OK) {
            d = int_const(s, cfg, m->name, toks, nt, v, uns, at);
        } else {
            /* a single string literal (C99 6.4.5 adjacent literals concatenate) */
            bool all_str = nin > 0;
            bool is_ptr_cast = false;

            for (uint32_t i = 0; i < nin; i++) {
                if (inner[i].kind != CTK_STRING)
                    all_str = false;
                if (ctok_is(&inner[i], "*"))
                    is_ptr_cast = true;
            }
            if (all_str)
                d = string_const(s, m->name, inner, nin, at);
            else if (is_ptr_cast && nin >= 4 && ctok_is(&inner[0], "(") &&
                     ctok_is(&inner[nin - 1], "0")) {
                why = "a null pointer constant is not an integer constant expression (Q67)";
            } else
                d = float_const(s, m->name, toks, nt, at, &why);
        }
        if (!d) {
            cinc_untr_add(s, untr, m->name, "macro", hdr,
                          why ? why
                              : "the expansion is not an integer, string or float "
                                "constant expression (Q67)", 0);
            continue;
        }
        hdefs_buf_push(&buf, &bn, &bcap, d);
        out->v = buf;
        out->n = bn;
    }
    if (bn > init_n) {
        HirDef **nv = arena_alloc(s->arena, (size_t)bn * sizeof *nv);

        memcpy(nv, buf, (size_t)bn * sizeof *nv);
        out->v = nv;
        out->n = bn;
    }
    free(buf);
    return 0;
}
