#include "sci_int.h"

#include <stdarg.h>
#include <string.h>

#include "codes.h"
#include "interface.h"
#include "prelude.h"
#include "scope.h"
#include "syntax/ast.h"

static Pos pos_of(const SciCtx *cx, const SexpNode *n) {
    return (Pos){ cx ? cx->file : 0, n ? n->off : 0 };
}

static void bad(SciCtx *cx, const SexpNode *n, const char *fmt, ...) {
    char buf[256];
    va_list ap;

    if (!cx || !cx->d)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    (void)diag_add(cx->d, SEV_ERROR, E_114, pos_of(cx, n), "%s", buf);
}

static SexpNode *sym_atom(SciCtx *cx, Sym s) {
    const char *p = intern_str(cx->s->in, s, NULL);

    return sexp_make_atom(cx->a, p ? p : "?");
}

static SexpNode *u64_atom(SciCtx *cx, uint64_t v) {
    char buf[24];

    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    return sexp_make_atom(cx->a, buf);
}

static SexpNode *tagged(SciCtx *cx, const char *tag, SexpNode *const *kids, size_t n) {
    SexpNode **v = arena_alloc(cx->a, (n + 1) * sizeof *v);

    v[0] = sexp_make_atom(cx->a, tag);
    if (n)
        memcpy(v + 1, kids, n * sizeof *v);
    return sexp_make_list(cx->a, v, n + 1);
}

static SexpNode *tag0(SciCtx *cx, const char *tag) {
    return tagged(cx, tag, NULL, 0);
}

const char *sci_module_rel(const Module *m) {
    return (m && m->rel) ? m->rel : "";
}

static const char *def_rel(const HirDef *d) {
    return (d && d->unit) ? sci_module_rel(d->unit->mod) : "";
}

static HirDef *items_find(const HirDefs *ds, Sym name) {
    for (uint32_t i = 0; ds && i < ds->n; i++)
        if (ds->v[i] && ds->v[i]->name == name)
            return ds->v[i];
    return NULL;
}

static HirDef *module_find(const Module *m, Sym name) {
    HirDef *d;

    if (!m)
        return NULL;
    if (m->exp) {
        d = scope_member(m->exp->pub, name);
        if (!d)
            d = items_find(&m->exp->hidden, name);
        if (!d)
            d = items_find(&m->exp->ctclosure, name);
        if (d)
            return d;
    }
    if (m->unit) {
        d = scope_member(m->unit->scope, name);
        if (!d)
            d = items_find(&m->unit->items, name);
        if (!d)
            d = items_find(&m->unit->hidden, name);
        if (d)
            return d;
    }
    return NULL;
}

HirDef *sci_resolve_name(SciCtx *cx, const char *rel, Sym name) {
    Sema *s = cx->s;
    HirDef *d;

    if (cx->params) {
        d = scope_member(cx->params, name);
        if (d)
            return d;
    }
    if (!rel || !*rel) {
        if (cx->mod && (d = module_find(cx->mod, name)) != NULL)
            return d;
    } else {
        for (uint32_t i = 0; i < s->nmods; i++)
            if (s->mods[i]->rel && strcmp(s->mods[i]->rel, rel) == 0 &&
                (d = module_find(s->mods[i], name)) != NULL)
                return d;
    }
    d = scope_member(prelude_scope(s), name);
    return d ? d : prelude_prim(s, name);
}

static HirDef *ctor_def(Sema *s, Sym name) {
    HirDef *d = prelude_prim(s, name);

    if (d && d->kind == DK_CTOR)
        return d;
    d = scope_member(prelude_scope(s), name);
    if (d)
        return d;
    d = hdef_new(s, DK_CTOR, name, (Pos){ 0, 0 }, NULL);
    d->flags |= DF_PRELUDE;
    scope_declare(prelude_scope(s), d);
    return d;
}

/* ---- const terms ---- */

static bool param_def(const HirDef *d) {
    return d && (d->kind == DK_LOCAL || d->kind == DK_PARAM || d->kind == DK_TPARAM ||
                 d->kind == DK_CPARAM || d->kind == DK_LPARAM);
}

SexpNode *sci_term_to_sexp(SciCtx *cx, const HirExpr *e) {
    SexpNode *k[4];

    if (!e)
        return sexp_make_atom(cx->a, "_");
    switch (e->kind) {
    case HX_INT:
        return u64_atom(cx, e->lit.u.i.mag);
    case HX_BOOL:
        return sexp_make_atom(cx->a, e->lit.u.b ? "true" : "false");
    case HX_CHAR:
        k[0] = u64_atom(cx, e->lit.u.ch);
        return tagged(cx, "char", k, 1);
    case HX_DEF:
    case HX_QUAL:
    case HX_LOCAL:
        if (param_def(e->def)) {
            k[0] = sym_atom(cx, e->def->name);
            return tagged(cx, "var", k, 1);
        }
        k[0] = sexp_make_string(cx->a, def_rel(e->def), strlen(def_rel(e->def)));
        k[1] = sym_atom(cx, e->def ? e->def->name : e->name);
        return tagged(cx, "ref", k, 2);
    case HX_TYPE:
        k[0] = sci_ty_to_sexp(cx, e->tyarg);
        return tagged(cx, "ty", k, 1);
    case HX_UNARY:
        k[0] = u64_atom(cx, e->op);
        k[1] = sci_term_to_sexp(cx, e->a);
        return tagged(cx, "un", k, 2);
    case HX_BINARY:
        k[0] = u64_atom(cx, e->op);
        k[1] = sci_term_to_sexp(cx, e->a);
        k[2] = sci_term_to_sexp(cx, e->b);
        return tagged(cx, "bin", k, 3);
    case HX_CAST:
        k[0] = sci_ty_to_sexp(cx, e->tyarg);
        k[1] = sci_term_to_sexp(cx, e->a);
        return tagged(cx, "as", k, 2);
    default:
        return tag0(cx, "opaque");
    }
}

static bool atom_is(const SexpNode *n, const char *s) {
    return sexp_is_atom(n, s);
}

static bool child_u64(const SexpNode *n, size_t i, uint64_t *out) {
    return sexp_u64(sexp_child(n, i), out);
}

static HirExpr *term_err(SciCtx *cx, const SexpNode *n, const char *what) {
    bad(cx, n, "malformed const term: %s", what);
    return hexpr_new(cx->s, HX_ERR, pos_of(cx, n));
}

HirExpr *sci_term_from_sexp(SciCtx *cx, const SexpNode *n) {
    Sema *s = cx->s;
    SexpNode *h;
    uint64_t v;
    HirExpr *e;

    if (!n || atom_is(n, "_"))
        return NULL;
    e = hexpr_new(s, HX_ERR, pos_of(cx, n));
    if (sexp_kind(n) == SEXP_ATOM) {
        if (sexp_u64(n, &v)) {
            e->kind = HX_INT;
            e->lit.u.i.mag = v;
            return e;
        }
        if (atom_is(n, "true") || atom_is(n, "false")) {
            e->kind = HX_BOOL;
            e->lit.u.b = atom_is(n, "true");
            return e;
        }
        bad(cx, n, "unknown const term atom");
        return e;
    }
    if (sexp_kind(n) != SEXP_LIST) {
        bad(cx, n, "const term is not a list");
        return e;
    }
    h = sexp_head(n);
    if (atom_is(h, "char") && child_u64(n, 1, &v)) {
        e->kind = HX_CHAR;
        e->lit.u.ch = (uint32_t)v;
        return e;
    }
    if (atom_is(h, "var")) {
        SexpNode *nm = sexp_child(n, 1);
        size_t len = 0;
        const char *txt = sexp_atom_text(nm, &len);

        if (txt) {
            Sym sym = intern(s->in, txt, len);
            HirDef *d = cx->params ? scope_member(cx->params, sym) : NULL;

            if (!d) {
                d = hdef_new(s, DK_CPARAM, sym, pos_of(cx, nm), NULL);
                if (cx->params)
                    scope_declare(cx->params, d);
            }
            e->kind = HX_LOCAL;
            e->def = d;
        }
        return e;
    }
    if (atom_is(h, "ref")) {
        SexpNode *r = sexp_child(n, 1), *nm = sexp_child(n, 2);
        size_t rl = 0, nl = 0;
        const char *rel = sexp_str_data(r, &rl);
        const char *txt = sexp_atom_text(nm, &nl);

        (void)rl;
        if (rel && txt) {
            Sym sym = intern(s->in, txt, nl);

            e->kind = HX_DEF;
            e->def = sci_resolve_name(cx, rel, sym);
            e->name = sym;
        }
        return e;
    }
    if (atom_is(h, "ty")) {
        e->kind = HX_TYPE;
        e->tyarg = sci_ty_from_sexp(cx, sexp_child(n, 1));
        return e;
    }
    if (atom_is(h, "un") && child_u64(n, 1, &v)) {
        e->kind = HX_UNARY;
        e->op = (uint32_t)v;
        e->a = sci_term_from_sexp(cx, sexp_child(n, 2));
        return e;
    }
    if (atom_is(h, "bin") && child_u64(n, 1, &v)) {
        e->kind = HX_BINARY;
        e->op = (uint32_t)v;
        e->a = sci_term_from_sexp(cx, sexp_child(n, 2));
        e->b = sci_term_from_sexp(cx, sexp_child(n, 3));
        return e;
    }
    if (atom_is(h, "as")) {
        e->kind = HX_CAST;
        e->tyarg = sci_ty_from_sexp(cx, sexp_child(n, 1));
        e->a = sci_term_from_sexp(cx, sexp_child(n, 2));
        return e;
    }
    if (atom_is(h, "opaque"))
        return e;
    return term_err(cx, n, "unknown form");
}

/* ---- types ---- */

static HirTy *hty(SciCtx *cx, HirTyKind k, const SexpNode *n) {
    return hty_new(cx->s, k, pos_of(cx, n));
}

static void read_tys(SciCtx *cx, const SexpNode *from, uint32_t first, HirTys *out) {
    size_t n = sexp_child_count(from);

    if (n <= first)
        return;
    out->v = arena_alloc(cx->a, (n - first) * sizeof *out->v);
    for (size_t i = first; i < n; i++)
        out->v[out->n++] = sci_ty_from_sexp(cx, sexp_child(from, i));
}

static SexpNode *ty_params(SciCtx *cx, const HirTys *args, const HirTy *inner) {
    SexpNode **v = arena_alloc(cx->a, (args->n + (inner ? 1 : 0)) * sizeof *v);
    uint32_t k = 0;

    if (inner)
        v[k++] = sci_ty_to_sexp(cx, inner);
    for (uint32_t i = 0; i < args->n; i++)
        v[k++] = sci_ty_to_sexp(cx, args->v[i]);
    return sexp_make_list(cx->a, v, k);
}

static SexpNode *write_name(SciCtx *cx, const HirTy *t) {
    const HirDef *d = t->def;
    bool is_ctor = d && d->kind == DK_CTOR;
    uint32_t n = 2 + t->args.n;
    SexpNode **v = arena_alloc(cx->a, (n + (is_ctor ? 0 : 1)) * sizeof *v);
    uint32_t k = 0;

    v[k++] = sexp_make_atom(cx->a, is_ctor ? "ctor" : "name");
    if (!is_ctor)
        v[k++] = sexp_make_string(cx->a, def_rel(d), strlen(def_rel(d)));
    v[k++] = sym_atom(cx, d ? d->name : 0);
    for (uint32_t i = 0; i < t->args.n; i++)
        v[k++] = sci_ty_to_sexp(cx, t->args.v[i]);
    return sexp_make_list(cx->a, v, k);
}

/* A prefix type (`&T`, `^T`, `own T`, `ptr const T`, `ref(a, T)`, ...) has no
   `def`: the operator lives in the AST node that hir_build_ty keeps on the
   HIR type, and ty_ctor rebuilds the type from it.  Writing such a node as
   `(anon ...)` loses the constructor - `ptr const c_char` became an anonymous
   ADT with two arguments, `&i32` and `^i32` became the same anonymous record
   and `own u8` repeated its operand - so the interface could not round-trip.
   Record the constructor and its argument view exactly as ty_ctor takes them
   (`word_args`/`one_arg` in ty_ctor.c). */
static SexpNode *write_ctor(SciCtx *cx, const char *name, const HirTy *t,
                            bool word) {
    const HirTy *tup = NULL, *only = NULL;
    SexpNode **v;
    uint32_t n;

    if (word) {
        const HirTy *a = t->args.n ? t->args.v[0] : t->inner;

        if (t->args.n <= 1 && a && a->kind == HT_TUPLE)
            tup = a;
        else if (t->args.n == 1)
            only = t->args.v[0];
        else
            only = t->inner;
    } else {
        only = t->inner;
    }
    n = tup ? tup->args.n : (only ? 1 : 0);
    v = arena_alloc(cx->a, (n + 2) * sizeof *v);
    v[0] = sexp_make_atom(cx->a, "ctor");
    v[1] = sexp_make_atom(cx->a, name);
    for (uint32_t i = 0; i < n; i++)
        v[i + 2] = sci_ty_to_sexp(cx, tup ? tup->args.v[i] : only);
    return sexp_make_list(cx->a, v, n + 2);
}

static SexpNode *write_prefix(SciCtx *cx, const HirTy *t) {
    switch (t->ast->aux) {
    case TYPFX_AMP: return write_ctor(cx, "ref", t, false);
    case TYPFX_CARET: return write_ctor(cx, "mut", t, false);
    case TYPFX_WORD: {
        const char *nm = intern_str(cx->s->in, t->ast->name, NULL);

        if (nm)
            return write_ctor(cx, nm, t, true);
        break;
    }
    default: break;   /* TYPFX_CONST is HT_CONST; anything else: keep anon */
    }
    return NULL;
}

SexpNode *sci_ty_to_sexp(SciCtx *cx, const HirTy *t) {
    SexpNode *k[3];

    if (!t)
        return sexp_make_atom(cx->a, "_");
    switch (t->kind) {
    case HT_ERR: return tag0(cx, "err");
    case HT_HOLE: return tag0(cx, "hole");
    case HT_NAME:
        if (t->def && t->def->kind == DK_PRIM && !t->inner && !t->args.n) {
            k[0] = sym_atom(cx, t->def->name);
            return tagged(cx, "prim", k, 1);
        }
        if (t->def)
            return write_name(cx, t);
        if (t->ast && t->ast->kind == NK_TY_PREFIX) {
            SexpNode *p = write_prefix(cx, t);

            if (p)
                return p;
        }
        {
            SexpNode **v = arena_alloc(cx->a, (2 + t->args.n) * sizeof *v);
            uint32_t n = 0;

            v[n++] = sexp_make_atom(cx->a, "anon");
            v[n++] = sci_ty_to_sexp(cx, t->inner);
            for (uint32_t i = 0; i < t->args.n; i++)
                v[n++] = sci_ty_to_sexp(cx, t->args.v[i]);
            return sexp_make_list(cx->a, v, n);
        }
    case HT_ARRAY:
        k[0] = sci_term_to_sexp(cx, t->len);
        k[1] = sci_ty_to_sexp(cx, t->inner);
        return tagged(cx, "array", k, 2);
    case HT_SLICE:
        k[0] = sci_ty_to_sexp(cx, t->inner);
        return tagged(cx, "slice", k, 1);
    case HT_TUPLE: {
        SexpNode **v = arena_alloc(cx->a, t->args.n * sizeof *v);

        for (uint32_t i = 0; i < t->args.n; i++)
            v[i] = sci_ty_to_sexp(cx, t->args.v[i]);
        return tagged(cx, "tuple", v, t->args.n);
    }
    case HT_FN:
        k[0] = ty_params(cx, &t->args, NULL);
        k[1] = sci_ty_to_sexp(cx, t->inner);
        return tagged(cx, "fn", k, 2);
    case HT_RESULT:
        k[0] = sci_ty_to_sexp(cx, t->inner);
        k[1] = sci_ty_to_sexp(cx, t->inner2);
        return tagged(cx, "result", k, 2);
    case HT_CONST:
        k[0] = sci_ty_to_sexp(cx, t->inner);
        return tagged(cx, "const", k, 1);
    case HT_PARAM:
        k[0] = sym_atom(cx, t->def ? t->def->name : 0);
        return tagged(cx, "param", k, 1);
    case HT_LIFE:
        k[0] = t->def ? sym_atom(cx, t->def->name) : sexp_make_atom(cx->a, "static");
        return tagged(cx, "life", k, 1);
    case HT_VALUE:
        k[0] = sci_term_to_sexp(cx, t->len ? t->len : t->expr);
        return tagged(cx, "value", k, 1);
    case HT_TYPEOF:
        k[0] = sci_term_to_sexp(cx, t->expr);
        return tagged(cx, "typeof", k, 1);
    }
    return tag0(cx, "err");
}

static bool atom_sym(SciCtx *cx, const SexpNode *n, Sym *out) {
    size_t len = 0;
    const char *txt = sexp_atom_text(n, &len);

    if (!txt)
        return false;
    *out = intern(cx->s->in, txt, len);
    return true;
}

static void read_fn_params(SciCtx *cx, const SexpNode *list, HirTys *out) {
    size_t n = sexp_child_count(list);

    if (!n)
        return;
    out->v = arena_alloc(cx->a, n * sizeof *out->v);
    for (size_t i = 0; i < n; i++)
        out->v[out->n++] = sci_ty_from_sexp(cx, sexp_child(list, i));
}

static HirTy *read_name(SciCtx *cx, const SexpNode *n, bool ctor) {
    HirTy *t = hty(cx, HT_NAME, n);
    Sym name = 0;

    if (ctor) {
        if (atom_sym(cx, sexp_child(n, 1), &name))
            t->def = ctor_def(cx->s, name);
        else
            bad(cx, n, "constructor name is not an atom");
        read_tys(cx, n, 2, &t->args);
        return t;
    }
    {
        SexpNode *r = sexp_child(n, 1);
        size_t rl = 0;
        const char *rel = sexp_str_data(r, &rl);

        (void)rl;
        if (!rel) {
            bad(cx, n, "type name has no module path");
            return t;
        }
        if (!atom_sym(cx, sexp_child(n, 2), &name)) {
            bad(cx, n, "type name is not an atom");
            return t;
        }
        t->def = sci_resolve_name(cx, rel, name);
        if (!t->def) {
            HirDef *d;
            HirUnit *u;
            Module *m;

            bad(cx, n, "unknown type name");
            d = hdef_new(cx->s, DK_NONE, name, pos_of(cx, n), NULL);
            u = arena_alloc(cx->a, sizeof *u);
            m = arena_alloc(cx->a, sizeof *m);
            m->rel = arena_strndup(cx->a, rel, strlen(rel));
            u->mod = m;
            d->unit = u;
            t->def = d;
        }
        read_tys(cx, n, 3, &t->args);
    }
    return t;
}

HirTy *sci_ty_from_sexp(SciCtx *cx, const SexpNode *n) {
    Sema *s = cx->s;
    SexpNode *h;
    HirTy *t;
    Sym name = 0;

    if (!n || atom_is(n, "_"))
        return NULL;
    if (sexp_kind(n) != SEXP_LIST) {
        bad(cx, n, "type is not a list");
        return hty(cx, HT_ERR, n);
    }
    h = sexp_head(n);
    if (atom_is(h, "err"))
        return hty(cx, HT_ERR, n);
    if (atom_is(h, "hole"))
        return hty(cx, HT_HOLE, n);
    if (atom_is(h, "prim")) {
        t = hty(cx, HT_NAME, n);
        if (atom_sym(cx, sexp_child(n, 1), &name))
            t->def = prelude_prim(s, name);
        if (!t->def)
            bad(cx, n, "unknown primitive");
        return t;
    }
    if (atom_is(h, "ctor"))
        return read_name(cx, n, true);
    if (atom_is(h, "name"))
        return read_name(cx, n, false);
    if (atom_is(h, "anon")) {
        t = hty(cx, HT_NAME, n);
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 1));
        read_tys(cx, n, 2, &t->args);
        return t;
    }
    if (atom_is(h, "array")) {
        t = hty(cx, HT_ARRAY, n);
        t->len = sci_term_from_sexp(cx, sexp_child(n, 1));
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 2));
        return t;
    }
    if (atom_is(h, "slice")) {
        t = hty(cx, HT_SLICE, n);
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 1));
        return t;
    }
    if (atom_is(h, "tuple")) {
        t = hty(cx, HT_TUPLE, n);
        read_tys(cx, n, 1, &t->args);
        return t;
    }
    if (atom_is(h, "fn")) {
        t = hty(cx, HT_FN, n);
        read_fn_params(cx, sexp_child(n, 1), &t->args);
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 2));
        return t;
    }
    if (atom_is(h, "result")) {
        t = hty(cx, HT_RESULT, n);
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 1));
        t->inner2 = sci_ty_from_sexp(cx, sexp_child(n, 2));
        return t;
    }
    if (atom_is(h, "const")) {
        t = hty(cx, HT_CONST, n);
        t->inner = sci_ty_from_sexp(cx, sexp_child(n, 1));
        return t;
    }
    if (atom_is(h, "param")) {
        t = hty(cx, HT_PARAM, n);
        if (atom_sym(cx, sexp_child(n, 1), &name)) {
            t->def = cx->params ? scope_member(cx->params, name) : NULL;
            if (!t->def) {
                t->def = hdef_new(s, DK_TPARAM, name, pos_of(cx, n), NULL);
                if (cx->params)
                    scope_declare(cx->params, t->def);
            }
        } else {
            bad(cx, n, "type parameter name is not an atom");
        }
        return t;
    }
    if (atom_is(h, "life")) {
        SexpNode *nm = sexp_child(n, 1);

        t = hty(cx, HT_LIFE, n);
        if (atom_is(nm, "static"))
            return t;
        if (atom_sym(cx, nm, &name)) {
            t->def = cx->params ? scope_member(cx->params, name) : NULL;
            if (!t->def) {
                t->def = hdef_new(s, DK_LPARAM, name, pos_of(cx, n), NULL);
                if (cx->params)
                    scope_declare(cx->params, t->def);
            }
        } else {
            bad(cx, n, "lifetime name is not an atom");
        }
        return t;
    }
    if (atom_is(h, "value")) {
        t = hty(cx, HT_VALUE, n);
        t->len = sci_term_from_sexp(cx, sexp_child(n, 1));
        return t;
    }
    if (atom_is(h, "typeof")) {
        t = hty(cx, HT_TYPEOF, n);
        t->expr = sci_term_from_sexp(cx, sexp_child(n, 1));
        return t;
    }
    bad(cx, n, "unknown type form");
    return hty(cx, HT_ERR, n);
}
