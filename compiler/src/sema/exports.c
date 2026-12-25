/* Exports from an interface.
 *
 * `exports_from_sci` turns the `@decls` section of a parsed `.crafti` into the
 * `Exports` an importer resolves against: `HirDef` stubs with their signatures
 * read back through `sci_ty.c`, public names in `pub`, every private name in
 * `defscope` with `DF_HIDDEN` so resolution can tell E204 from E200, and the
 * compile-time closure in `ctclosure`. Hidden exports are declared in
 * the definition-site scope only: nothing names them from `pub`.
 *
 * Record kinds follow `sci_write.c` (and `sci_write_ct.c` for `ctfn`,
 * `const` values and `hidden-export`). Two passes: the first creates a stub
 * for every name so a later record's type can refer forward, the second
 * fills signatures and member scopes. */

#include "sci_doc.h"
#include "sci_int.h"

#include <stdlib.h>
#include <string.h>

#include "scope.h"
#include "modules.h"
#include "resolve.h"
#include "ct/expand_call.h"
#include "ct/rest.h"
#include "ct/value.h"
#include "syntax/ast.h"
#include "syntax/parser.h"

typedef struct ExpCtx {
    Sema *s;
    Module *mod;
    Exports *exp;
    SciCtx cx;
    HirUnit *unit;
    uint32_t seq;
} ExpCtx;

/* ---- small s-expression helpers ---- */

static const char *atom_of(const SexpNode *n) {
    return (n && n->kind == SEXP_ATOM) ? n->text : NULL;
}

static bool atom_is(const SexpNode *n, const char *s) {
    return n && n->kind == SEXP_ATOM && n->text && strcmp(n->text, s) == 0;
}

static const SexpNode *tagged(const SexpNode *n, const char *tag) {
    const SexpNode *k;

    for (k = n ? n->kids : NULL; k; k = k->next)
        if (k->kind == SEXP_LIST && atom_is(k->kids, tag))
            return k;
    return NULL;
}

static const SexpNode *value_of(const SexpNode *rec, const char *tag) {
    const SexpNode *n = tagged(rec, tag);

    return n && n->kids ? n->kids->next : NULL;
}

static bool has_atom(const SexpNode *rec, const char *tag) {
    const SexpNode *k;

    for (k = rec ? rec->kids : NULL; k; k = k->next)
        if (atom_is(k, tag))
            return true;
    return false;
}

static Sym intern_sym(ExpCtx *e, const char *txt) {
    return txt ? intern(e->s->in, txt, strlen(txt)) : 0;
}

/* The record name: the first bare atom after the tag, skipping the markers
 * that may precede it (`pub`, the `type` of a foreign declaration). */
static Sym rec_sym(ExpCtx *e, const SexpNode *rec) {
    const SexpNode *k;

    for (k = rec && rec->kids ? rec->kids->next : NULL; k; k = k->next)
        if (k->kind == SEXP_ATOM && !atom_is(k, "pub") && !atom_is(k, "type"))
            return intern_sym(e, k->text);
    return 0;
}

static Pos pos_of(const SexpNode *n) {
    return (Pos){ 0, n ? n->off : 0 };
}

static DefKind kind_from(const char *s) {
    if (!s)
        return DK_NONE;
    if (strcmp(s, "struct") == 0) return DK_STRUCT;
    if (strcmp(s, "enum") == 0) return DK_ENUM;
    if (strcmp(s, "union") == 0) return DK_UNION;
    if (strcmp(s, "alias") == 0) return DK_ALIAS;
    if (strcmp(s, "fn") == 0) return DK_FN;
    if (strcmp(s, "ctfn") == 0) return DK_CTFN;
    if (strcmp(s, "method") == 0) return DK_METHOD;
    if (strcmp(s, "foreign-fn") == 0) return DK_FOREIGN_FN;
    if (strcmp(s, "foreign-type") == 0) return DK_FOREIGN_TYPE;
    if (strcmp(s, "const") == 0) return DK_CONST;
    if (strcmp(s, "var") == 0) return DK_VAR;
    if (strcmp(s, "protocol") == 0) return DK_REQ;
    if (strcmp(s, "req-op") == 0) return DK_REQ_OP;
    if (strcmp(s, "protocol-op") == 0) return DK_REQ_OP;
    if (strcmp(s, "implement") == 0) return DK_SATISFY;
    if (strcmp(s, "law") == 0) return DK_LAW;
    if (strcmp(s, "test") == 0) return DK_TEST;
    if (strcmp(s, "module") == 0) return DK_MODULE;
    if (strcmp(s, "tparam") == 0 || strcmp(s, "type-param") == 0) return DK_TPARAM;
    if (strcmp(s, "cparam") == 0 || strcmp(s, "const-param") == 0) return DK_CPARAM;
    if (strcmp(s, "lparam") == 0 || strcmp(s, "lifetime-param") == 0) return DK_LPARAM;
    return DK_NONE;
}

static void defs_push(Sema *s, HirDefs *ds, HirDef *d) {
    HirDef **v = arena_alloc(s->arena, (ds->n + 1) * sizeof *v);

    if (ds->n)
        memcpy(v, ds->v, ds->n * sizeof *v);
    v[ds->n++] = d;
    ds->v = v;
}

/* ---- generics, where-clauses, pragmas ---- */

static void read_generics(ExpCtx *e, HirGenerics *g, const SexpNode *rec) {
    const SexpNode *gn = tagged(rec, "generics"), *k;
    uint32_t n = 0;

    if (!gn)
        return;
    for (k = gn->kids; k; k = k->next)
        if (k->kind == SEXP_LIST && k->kids)
            n++;
    if (!n)
        return;
    g->params.v = arena_alloc(e->s->arena, n * sizeof *g->params.v);
    for (k = gn->kids; k; k = k->next) {
        HirDef *gd;
        const SexpNode *tyn;

        if (k->kind != SEXP_LIST || !k->kids)
            continue;
        gd = hdef_new(e->s, kind_from(atom_of(k->kids)), rec_sym(e, k), pos_of(k), e->unit);
        tyn = tagged(k, "ty");
        if (tyn)
            gd->as.local.ty = sci_ty_from_sexp(&e->cx, tyn->kids ? tyn->kids->next : NULL);
        else if (k->kids->next && k->kids->next->next && k->kids->next->next->kind == SEXP_LIST)
            gd->as.local.ty = sci_ty_from_sexp(&e->cx, k->kids->next->next);
        scope_declare(e->cx.params, gd);
        g->params.v[g->params.n++] = gd;
    }
}

static void read_where(ExpCtx *e, HirGenerics *g, const SexpNode *rec) {
    const SexpNode *wh = tagged(rec, "where"), *k;
    uint32_t n = 0;

    if (!wh)
        return;
    for (k = wh->kids; k; k = k->next)
        if (k->kind == SEXP_LIST && atom_is(k->kids, "req"))
            n++;
    if (!n)
        return;
    g->where = arena_alloc(e->s->arena, n * sizeof *g->where);
    for (k = wh->kids; k; k = k->next) {
        const SexpNode *ref, *x;
        struct HirConstraint *c;

        if (k->kind != SEXP_LIST || !atom_is(k->kids, "req"))
            continue;
        c = &g->where[g->nwhere++];
        ref = k->kids->next;
        if (ref && ref->kind == SEXP_LIST && atom_is(ref->kids, "ref")) {
            const SexpNode *r = ref->kids->next;
            const SexpNode *nm = r ? r->next : NULL;

            c->req = sci_resolve_name(&e->cx, sexp_str_data(r, NULL), intern_sym(e, atom_of(nm)));
        }
        for (x = ref ? ref->next : NULL; x; x = x->next) {
            HirTy **grown;

            if (x->kind != SEXP_LIST)
                continue;
            grown = arena_alloc(e->s->arena, (c->args.n + 1) * sizeof *grown);
            if (c->args.n)
                memcpy(grown, c->args.v, c->args.n * sizeof *grown);
            grown[c->args.n++] = sci_ty_from_sexp(&e->cx, x);
            c->args.v = grown;
        }
        c->pos = pos_of(k);
    }
}

static void read_pragmas(const SexpNode *rec, uint32_t *flags, uint64_t *align) {
    const SexpNode *p = tagged(rec, "pragmas"), *k;

    if (!p)
        return;
    for (k = p->kids; k; k = k->next) {
        uint64_t v;

        if (atom_is(k, "packed")) *flags |= PR_PACKED;
        else if (atom_is(k, "non-exhaustive")) *flags |= PR_NON_EXHAUSTIVE;
        else if (atom_is(k, "no-copy")) *flags |= PR_NO_COPY;
        else if (atom_is(k, "must-consume")) *flags |= PR_MUST_CONSUME;
        else if (atom_is(k, "comptime-type-args")) *flags |= PR_COMPTIME_TYPE_ARGS;
        else if (atom_is(k, "dynamic")) *flags |= PR_DYNAMIC;
        else if (k->kind == SEXP_LIST && atom_is(k->kids, "align") &&
                 sexp_u64(k->kids->next, &v)) {
            *flags |= PR_ALIGN;
            if (align)
                *align = v;
        }
    }
}

/* ---- types and parameters ---- */

static HirDef *read_ref(ExpCtx *e, const SexpNode *n) {
    const SexpNode *r, *nm;

    if (!n || n->kind != SEXP_LIST || !atom_is(n->kids, "ref"))
        return NULL;
    r = n->kids->next;
    nm = r ? r->next : NULL;
    return sci_resolve_name(&e->cx, sexp_str_data(r, NULL), intern_sym(e, atom_of(nm)));
}

static bool param_entry(const SexpNode *k) {
    return k && k->kind == SEXP_LIST &&
           (atom_is(k->kids, "param") || atom_is(k->kids, "tparam") ||
            atom_is(k->kids, "cparam") || atom_is(k->kids, "lparam"));
}

static void read_typed_params(ExpCtx *e, HirDef *owner, HirDefs *out, const SexpNode *ps) {
    const SexpNode *k, *x;
    uint32_t n = 0;

    if (!ps)
        return;
    for (k = ps->kids; k; k = k->next)
        if (param_entry(k))
            n++;
    if (!n)
        return;
    out->v = arena_alloc(e->s->arena, n * sizeof *out->v);
    for (k = ps->kids; k; k = k->next) {
        HirDef *p;
        DefKind kind = DK_PARAM;

        if (!param_entry(k))
            continue;
        if (atom_is(k->kids, "tparam"))
            kind = DK_TPARAM;
        else if (atom_is(k->kids, "cparam"))
            kind = DK_CPARAM;
        else if (atom_is(k->kids, "lparam"))
            kind = DK_LPARAM;
        p = hdef_new(e->s, kind, 0, pos_of(k), e->unit);
        p->parent = owner;
        for (x = k->kids->next; x; x = x->next) {
            if (atom_is(x, "rest"))
                p->flags |= DF_REST;
            else if (atom_is(x, "var"))
                p->flags |= DF_MUTABLE;
            else if (x->kind == SEXP_ATOM && !p->name)
                p->name = intern_sym(e, x->text);
            else if (x->kind == SEXP_LIST)
                p->as.local.ty = sci_ty_from_sexp(&e->cx, x);
        }
        if (kind != DK_PARAM && p->name)
            scope_declare(e->cx.params, p);
        out->v[out->n++] = p;
    }
}

/* An unnamed parameter list `(params T T...)`, as in ctfn and hidden-export
 * signatures. A `comptime fn` also writes `(tparam NAME)`, `(rest CAT)` and
 * `(cat CAT)` so the kind and the syntax category survive the interface. */
static void read_type_params(ExpCtx *e, HirDef *owner, HirDefs *out, const SexpNode *ps) {
    const SexpNode *k;
    uint32_t n = 0;

    if (!ps)
        return;
    for (k = ps->kids; k; k = k->next)
        if (k->kind == SEXP_LIST)
            n++;
    if (!n)
        return;
    out->v = arena_alloc(e->s->arena, n * sizeof *out->v);
    for (k = ps->kids; k; k = k->next) {
        const char *h;
        HirDef *p;
        DefKind kind = DK_PARAM;

        if (k->kind != SEXP_LIST)
            continue;
        h = k->kids ? atom_of(k->kids) : NULL;
        if (h && (strcmp(h, "rest") == 0 || strcmp(h, "cat") == 0)) {
            int cat = ct_cat_from_name(atom_of(k->kids->next));

            p = hdef_new(e->s, DK_PARAM, 0, pos_of(k), e->unit);
            if (strcmp(h, "rest") == 0)
                p->flags |= DF_REST;
            p->flags2 |= CT_CAT_FLAGS(cat);
        } else {
            if (h && (strcmp(h, "tparam") == 0 || strcmp(h, "type-param") == 0))
                kind = DK_TPARAM;
            else if (h && (strcmp(h, "lparam") == 0 || strcmp(h, "lifetime-param") == 0))
                kind = DK_LPARAM;
            else if (h && (strcmp(h, "cparam") == 0 || strcmp(h, "const-param") == 0))
                kind = DK_CPARAM;
            if (kind == DK_TPARAM || kind == DK_LPARAM) {
                p = hdef_new(e->s, kind, rec_sym(e, k), pos_of(k), e->unit);
            } else {
                p = hdef_new(e->s, kind, 0, pos_of(k), e->unit);
                if (kind == DK_CPARAM)
                    p->as.local.ty = (k->kids && k->kids->next)
                                         ? sci_ty_from_sexp(&e->cx, k->kids->next)
                                         : NULL;
                else
                    p->as.local.ty = sci_ty_from_sexp(&e->cx, k);
            }
        }
        p->parent = owner;
        out->v[out->n++] = p;
    }
}

static void read_fn_flags(HirDef *d, const SexpNode *rec) {
    const SexpNode *f = tagged(rec, "flags"), *k;

    if (!f)
        return;
    for (k = f->kids; k; k = k->next) {
        if (atom_is(k, "unsafe")) d->flags |= DF_UNSAFE;
        else if (atom_is(k, "diverges")) d->flags |= DF_DIVERGES;
        else if (atom_is(k, "intrinsic")) d->flags |= DF_INTRINSIC;
        else if (atom_is(k, "inline")) d->attrs.flags |= PA_INLINE;
    }
}

/* ---- signature fillers ---- */

static void fill_agg(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *k;
    uint32_t n = 0;

    d->as.agg.members = scope_new(e->s, NULL, 5);
    read_pragmas(rec, &d->as.agg.pragmas, &d->as.agg.align);
    read_generics(e, &d->as.agg.gen, rec);
    read_where(e, &d->as.agg.gen, rec);
    for (k = rec->kids; k; k = k->next)
        if (k->kind == SEXP_LIST && atom_is(k->kids, "field"))
            n++;
    if (n)
        d->as.agg.fields.v = arena_alloc(e->s->arena, n * sizeof *d->as.agg.fields.v);
    for (k = rec->kids; k; k = k->next) {
        HirDef *f;
        const SexpNode *ty, *de;

        if (k->kind != SEXP_LIST || !atom_is(k->kids, "field"))
            continue;
        f = hdef_new(e->s, DK_FIELD, rec_sym(e, k), pos_of(k), e->unit);
        f->parent = d;
        if (has_atom(k, "pub"))
            f->flags |= DF_PUB;
        ty = value_of(k, "ty");
        f->as.field.ty = ty ? sci_ty_from_sexp(&e->cx, ty) : NULL;
        de = value_of(k, "default");
        f->as.field.default_expr = de ? sci_term_from_sexp(&e->cx, de) : NULL;
        scope_declare(d->as.agg.members, f);
        d->as.agg.fields.v[d->as.agg.fields.n++] = f;
    }
}

static void fill_enum(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *k, *und;
    uint32_t n = 0, dummy = 0;

    d->as.en.members = scope_new(e->s, NULL, 5);
    read_pragmas(rec, &d->as.en.pragmas, NULL);
    read_generics(e, &d->as.en.gen, rec);
    read_where(e, &d->as.en.gen, rec);
    (void)dummy;
    und = value_of(rec, "underlying");
    if (und)
        d->as.en.underlying = sci_ty_from_sexp(&e->cx, und);
    for (k = rec->kids; k; k = k->next)
        if (k->kind == SEXP_LIST && atom_is(k->kids, "variant"))
            n++;
    if (n)
        d->as.en.variants.v = arena_alloc(e->s->arena, n * sizeof *d->as.en.variants.v);
    for (k = rec->kids; k; k = k->next) {
        HirDef *v;
        const SexpNode *pl, *x;
        uint64_t u;

        if (k->kind != SEXP_LIST || !atom_is(k->kids, "variant"))
            continue;
        v = hdef_new(e->s, DK_VARIANT, rec_sym(e, k), pos_of(k), e->unit);
        v->parent = d;
        pl = tagged(k, "payload");
        for (x = pl ? pl->kids->next : NULL; x; x = x->next) {
            HirTy **grown;

            if (x->kind != SEXP_LIST)
                continue;
            grown = arena_alloc(e->s->arena, (v->as.variant.payload.n + 1) * sizeof *grown);
            if (v->as.variant.payload.n)
                memcpy(grown, v->as.variant.payload.v, v->as.variant.payload.n * sizeof *grown);
            grown[v->as.variant.payload.n++] = sci_ty_from_sexp(&e->cx, x);
            v->as.variant.payload.v = grown;
        }
        if (sexp_u64(value_of(k, "value"), &u)) {
            v->as.variant.disc = u;
            v->as.variant.has_disc = true;
        } else {
            const SexpNode *ex = value_of(k, "expr");

            if (ex)
                v->as.variant.value = sci_term_from_sexp(&e->cx, ex);
        }
        scope_declare(d->as.en.members, v);
        d->as.en.variants.v[d->as.en.variants.n++] = v;
    }
}

static void fill_alias(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *t;

    read_generics(e, &d->as.alias.gen, rec);
    read_where(e, &d->as.alias.gen, rec);
    t = value_of(rec, "target");
    d->as.alias.target = t ? sci_ty_from_sexp(&e->cx, t) : NULL;
}

static void fill_fn(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *self, *r, *cn;

    self = value_of(rec, "self");
    if (self)
        d->as.fn.self_ty = read_ref(e, self);
    read_generics(e, &d->as.fn.gen, rec);
    /* The parameter list before the `where` clause: a type parameter written
       in the list (`fn f(T: type, x: T) where Q(T)`) is declared in the
       reader's parameter scope by read_typed_params, and the constraint's
       argument has to resolve to it (SW-1). */
    read_typed_params(e, d, &d->as.fn.params, tagged(rec, "params"));
    read_where(e, &d->as.fn.gen, rec);
    r = value_of(rec, "ret");
    if (r)
        d->as.fn.ret = sci_ty_from_sexp(&e->cx, r);
    read_fn_flags(d, rec);
    cn = value_of(rec, "cname");
    if (cn)
        d->as.fn.cname = arena_strndup(e->s->arena, sexp_str_data(cn, NULL),
                                       strlen(sexp_str_data(cn, NULL)));
}

/* ---- constant values ---- */

static CtVal *val_new(ExpCtx *e, CtKind k) {
    CtVal *v = arena_alloc(e->s->arena, sizeof *v);

    memset(v, 0, sizeof *v);
    v->k = k;
    return v;
}

/* `(int TYPE N)`: TYPE is the writer's spelling of the value's width and
 * signedness (`i32`, `u64`, `untyped`). `isize`/`usize` are still read
 * because an interface written before that spelling was fixed may carry them;
 * 64 bits is what they meant. */
static bool int_shape(const char *name, int *bits, bool *sgn) {
    static const struct { const char *n; int bits; bool sgn; } tab[] = {
        { "untyped", 0, true }, { "isize", 64, true }, { "usize", 64, false },
        { "i8", 8, true },  { "i16", 16, true },  { "i32", 32, true },  { "i64", 64, true },
        { "u8", 8, false }, { "u16", 16, false }, { "u32", 32, false }, { "u64", 64, false },
    };

    for (size_t i = 0; name && i < sizeof tab / sizeof tab[0]; i++)
        if (strcmp(name, tab[i].n) == 0) {
            *bits = tab[i].bits;
            *sgn = tab[i].sgn;
            return true;
        }
    return false;
}

static const CtVal *val_from(ExpCtx *e, const SexpNode *n);

/* The `DEF` a `(struct (name...)...)` / `(enum (name...)...)` value names.
 * The record stores a type, so the definition comes back through the same
 * reader every other type reference uses. */
static const HirDef *val_agg_def(ExpCtx *e, const SexpNode *n) {
    HirTy *t = n ? sci_ty_from_sexp(&e->cx, n) : NULL;

    return t ? t->def : NULL;
}

static const CtVal *val_seq(ExpCtx *e, const SexpNode *n, CtKind k) {
    const SexpNode *c;
    size_t cnt = 0, i = 0;
    CtVal *v = val_new(e, k);
    CtVal *items;

    for (c = n->kids ? n->kids->next : NULL; c; c = c->next)
        cnt++;
    if (!cnt)
        return v;
    items = arena_alloc(e->s->arena, cnt * sizeof *items);
    for (c = n->kids->next; c; c = c->next) {
        const CtVal *x = (c->kind == SEXP_LIST) ? val_from(e, c) : NULL;

        if (!x)
            return NULL;
        items[i++] = *x;
    }
    v->as.arr.v = items;
    v->as.arr.n = i;
    return v;
}

static const CtVal *val_from(ExpCtx *e, const SexpNode *n) {
    const char *tag;
    uint64_t u = 0;
    size_t len = 0;
    const char *txt;

    if (!n)
        return NULL;
    if (n->kind == SEXP_ATOM) {
        if (atom_is(n, "true") || atom_is(n, "false")) {
            CtVal *v = val_new(e, CV_BOOL);

            v->as.b = atom_is(n, "true");
            return v;
        }
        return NULL;
    }
    if (n->kind != SEXP_LIST || !(tag = atom_of(n->kids)))
        return NULL;
    if (strcmp(tag, "void") == 0)
        return val_new(e, CV_VOID);
    if (strcmp(tag, "int") == 0) {
        int bits = 0;
        bool sgn = true;
        /* the shape and the magnitude are atoms, not strings */
        const char *shape = atom_of(sexp_child(n, 1));
        const char *num = atom_of(sexp_child(n, 2));
        CtVal *v;

        if (!int_shape(shape, &bits, &sgn) || !num)
            return NULL;
        v = val_new(e, CV_INT);
        v->bits = (int8_t)bits;
        v->sgn = sgn;
        if (sgn)
            v->as.i = strtoll(num, NULL, 10);
        else
            v->as.u = strtoull(num, NULL, 10);
        return v;
    }
    if (strcmp(tag, "char") == 0) {
        CtVal *v = val_new(e, CV_CHAR);

        if (!sexp_u64(sexp_child(n, 1), &u))
            return NULL;
        v->as.ch = (uint32_t)u;
        return v;
    }
    if (strcmp(tag, "str") == 0 || strcmp(tag, "bytes") == 0) {
        CtVal *v = val_new(e, strcmp(tag, "str") == 0 ? CV_STR : CV_BYTES);

        txt = sexp_str_data(sexp_child(n, 1), &len);
        if (txt && len) {
            char *copy = arena_alloc(e->s->arena, len + 1);

            memcpy(copy, txt, len);
            copy[len] = 0;
            v->as.s.p = copy;
            v->as.s.n = len;
        } else {
            v->as.s.p = "";
            v->as.s.n = 0;
        }
        return v;
    }
    if (strcmp(tag, "array") == 0)
        return val_seq(e, n, CV_ARRAY);
    if (strcmp(tag, "tuple") == 0)
        return val_seq(e, n, CV_TUPLE);
    if (strcmp(tag, "slice") == 0)
        return val_seq(e, n, CV_SLICE);
    if (strcmp(tag, "struct") == 0 || strcmp(tag, "enum") == 0) {
        const SexpNode *tyn = sexp_child(n, 1);
        const SexpNode *first = n->kids->next ? n->kids->next->next : NULL;
        const SexpNode *c;
        size_t cnt = 0, i = 0;
        CtVal *v = val_new(e, strcmp(tag, "struct") == 0 ? CV_STRUCT : CV_ENUM);
        CtVal *items;
        const HirDef *def = val_agg_def(e, tyn);

        v->as.agg.def = def;
        if (strcmp(tag, "enum") == 0) {
            const char *vn = atom_of(first);

            if (!sexp_u64(first, &u) && vn && def && def->kind == DK_ENUM) {
                for (uint32_t k = 0; k < def->as.en.variants.n; k++)
                    if (def->as.en.variants.v[k] &&
                        strcmp(intern_str(e->s->in, def->as.en.variants.v[k]->name, NULL), vn) == 0)
                        u = k;
            }
            v->as.agg.variant = (uint32_t)u;
            first = first ? first->next : NULL;
        }
        for (c = first; c; c = c->next)
            cnt++;
        if (cnt) {
            items = arena_alloc(e->s->arena, cnt * sizeof *items);
            for (c = first; c; c = c->next) {
                const CtVal *x = (c->kind == SEXP_LIST) ? val_from(e, c) : NULL;

                if (!x)
                    return NULL;
                items[i++] = *x;
            }
            v->as.agg.v = items;
            v->as.agg.n = i;
        }
        return v;
    }
    if (strcmp(tag, "type") == 0) {
        CtVal *v = val_new(e, CV_TYPE);

        v->as.ty = sci_ty_from_sexp(&e->cx, sexp_child(n, 1));
        return v->as.ty ? v : NULL;
    }
    if (strcmp(tag, "token") == 0)
        return val_new(e, CV_TOKEN);
    if (strcmp(tag, "prop") == 0)
        return val_new(e, CV_PROP);
    return NULL;                        /* (opaque): no value is known */
}

/* A compile-time constant's evaluated value: `(val V)` in a `const` record.
 * The writer has recorded it since, but nothing read it back, so a
 * consumer of the unit saw a constant with a type and no value — a quote that
 * named it kept the (def...) reference instead of folding, and lowering then
 * emitted a C symbol the importing unit never declares. */
static void fill_const(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *t = value_of(rec, "ty"), *init = value_of(rec, "init");
    const SexpNode *val = value_of(rec, "val");

    d->as.cnst.ty = t ? sci_ty_from_sexp(&e->cx, t) : NULL;
    d->as.cnst.init = init ? sci_term_from_sexp(&e->cx, init) : NULL;
    if (val) {
        const CtVal *v = val_from(e, val);

        if (v) {
            d->as.cnst.cval = v;
            d->state = DS_VALUE_DONE;
        }
    }
}

static void fill_req(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *pr, *k, *x;
    uint32_t nops = 0, nlaws = 0;

    read_generics(e, &d->as.req.gen, rec);
    /* each parameter definition's owner is the protocol, so an
       operation signature elaborated from the record re-keys (parameter ->
       (protocol, index)) the same way the source protocol's does. */
    for (uint32_t gi = 0; gi < d->as.req.gen.params.n; gi++)
        if (d->as.req.gen.params.v[gi])
            d->as.req.gen.params.v[gi]->parent = d;
    read_where(e, &d->as.req.gen, rec);
    /* the `out` parameter mask restores each parameter's DF_OUT. */
    {
        const SexpNode *om = value_of(rec, "out");
        uint64_t mask = 0;

        if (om && sexp_u64(om, &mask)) {
            uint32_t oi;

            for (oi = 0; oi < d->as.req.gen.params.n && oi < 64; oi++)
                if (mask & ((uint64_t)1 << oi))
                    d->as.req.gen.params.v[oi]->flags |= DF_OUT;
        }
    }
    pr = tagged(rec, "prereq");
    for (x = pr ? pr->kids->next : NULL; x; x = x->next) {
        HirTy **grown;

        if (x->kind != SEXP_LIST)
            continue;
        grown = arena_alloc(e->s->arena, (d->as.req.prereqs.n + 1) * sizeof *grown);
        if (d->as.req.prereqs.n)
            memcpy(grown, d->as.req.prereqs.v, d->as.req.prereqs.n * sizeof *grown);
        grown[d->as.req.prereqs.n++] = sci_ty_from_sexp(&e->cx, x);
        d->as.req.prereqs.v = grown;
    }
    for (k = rec->kids; k; k = k->next) {
        if (k->kind != SEXP_LIST)
            continue;
        if (atom_is(k->kids, "op")) nops++;
        else if (atom_is(k->kids, "law")) nlaws++;
    }
    if (nops)
        d->as.req.ops.v = arena_alloc(e->s->arena, nops * sizeof *d->as.req.ops.v);
    if (nlaws)
        d->as.req.laws.v = arena_alloc(e->s->arena, nlaws * sizeof *d->as.req.laws.v);
    for (k = rec->kids; k; k = k->next) {
        HirDef *nd;
        bool is_op;

        if (k->kind != SEXP_LIST || !(atom_is(k->kids, "op") || atom_is(k->kids, "law")))
            continue;
        is_op = atom_is(k->kids, "op");
        nd = hdef_new(e->s, is_op ? DK_REQ_OP : DK_LAW,
                      intern_sym(e, atom_of(k->kids->next)), pos_of(k), e->unit);
        nd->parent = d;
        if (is_op) {
            const SexpNode *ps = tagged(k, "params");

            if (ps) {
                HirScope *saved = e->cx.params;
                HirScope *opsc = scope_new(e->s, saved, 2);
                uint32_t gi;

                /* sci_ty's resolver reads cx->params directly, not through
                   parents, so the protocol's parameters are visible in
                   the operation's scope too. */
                for (gi = 0; gi < d->as.req.gen.params.n; gi++)
                    if (d->as.req.gen.params.v[gi])
                        scope_declare(opsc, d->as.req.gen.params.v[gi]);
                e->cx.params = opsc;
                read_generics(e, &nd->as.fn.gen, k);
                read_typed_params(e, nd, &nd->as.fn.params, ps);
                read_where(e, &nd->as.fn.gen, k);
                if (value_of(k, "ret"))
                    nd->as.fn.ret = sci_ty_from_sexp(&e->cx, value_of(k, "ret"));
                read_fn_flags(nd, k);
                e->cx.params = saved;
                nd->state = DS_SIG_DONE;
            }
            d->as.req.ops.v[d->as.req.ops.n++] = nd;
        } else {
            d->as.req.laws.v[d->as.req.laws.n++] = nd;
        }
    }
}

static void fill_law(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *m;

    read_generics(e, &d->as.law.gen, rec);
    read_where(e, &d->as.law.gen, rec);
    m = value_of(rec, "mode");
    if (m && !atom_is(m, "none") && !atom_is(m, "open"))
        d->as.law.mode = intern_sym(e, atom_of(m));
}

/* Rebuild a `comptime fn` from the padded source text its `(body (origin "REL" L C)
 * "TEXT")` record carries. Parsing the text through the real Ast and SrcMap
 * keeps the original file, line and column, so diagnostics and `#line` map
 * back to where the macro was written. The HIR is built in the defining
 * unit's scope (DEFSCOPE) so a free name of a quote resolves at the
 * definition site, not in the importer. */
static bool fill_ctfn_body(ExpCtx *e, HirDef *d, const SexpNode *body) {
    const SexpNode *orig = body->kids ? body->kids->next : NULL;
    const SexpNode *txt = orig ? orig->next : NULL;
    const Node *file, *fn = NULL;
    const char *path;
    const char *src;
    size_t len = 0;
    ParseOpts po;
    HirScope *sc;

    if (!orig || orig->kind != SEXP_LIST || !txt || txt->kind != SEXP_STRING)
        return false;
    path = sexp_str_data(orig->kids ? orig->kids->next : NULL, NULL);
    src = sexp_str_data(txt, &len);
    if (!path || !src || !len)
        return false;
    memset(&po, 0, sizeof po);
    /* A bodiless `comptime fn` record is a compiler-provided declaration; the
       interface is the only place it can be read back. */
    po.compiler_unit = true;
    file = parse_buffer(e->s->ast, path, src, len, &po);
    if (!file)
        return false;
    for (uint32_t i = 0; i < file->list.n && !fn; i++) {
        const Node *it = file->list.v[i];

        if (!it)
            continue;
        if (it->kind == NK_FN) {
            fn = it;
            break;
        }
        /* A theorem body is serialised with its `theorem` head; the proof def
           is the NK_FN child of the desugared pair. */
        if (it->kind == NK_THEOREM)
            for (uint32_t k = 0; k < it->list.n; k++)
                if (it->list.v[k] && it->list.v[k]->kind == NK_FN) {
                    fn = it->list.v[k];
                    break;
                }
    }
    if (!fn)
        return false;

    sc = scope_new(e->s, e->unit->scope, 2);
    if (fn->list.n) {
        d->as.fn.params.v = arena_alloc(e->s->arena,
                                        fn->list.n * sizeof *d->as.fn.params.v);
        d->as.fn.params.n = 0;
        for (uint32_t i = 0; i < fn->list.n; i++) {
            const Node *p = fn->list.v[i];
            HirDef *pd;

            if (!p)
                continue;
            if (p->kind == NK_GPARAM) {
                pd = hdef_new(e->s, DK_TPARAM, p->name, node_pos(p), e->unit);
                pd->ast = p;
                pd->as.local.ty = p->a ? hir_type(e->s, sc, p->a) : NULL;
            } else {
                int rc = (p->flags & NF_REST) && p->a ? ct_rest_cat_ast(e->s, p->a)
                                                       : CT_REST_NONE;

                pd = hdef_new(e->s, DK_PARAM, p->name, node_pos(p), e->unit);
                pd->ast = p;
                pd->flags |= (p->flags & NF_REST) ? DF_REST : 0;
                pd->flags |= (p->flags & NF_VAR) ? DF_MUTABLE : 0;
                pd->as.local.ty = (p->a && rc == CT_REST_NONE)
                                      ? hir_type(e->s, sc, p->a) : NULL;
            }
            scope_declare(sc, pd);
            d->as.fn.params.v[d->as.fn.params.n++] = pd;
        }
    }
    d->ast = fn;
    if (fn->b)
        d->as.fn.ret = hir_type(e->s, sc, fn->b);
    if (fn->c) {
        bool prev = ct_expand_ctfn_active();

        ct_expand_ctfn(true);
        d->as.fn.body = hir_block(e->s, sc, fn->c);
        ct_expand_ctfn(prev);
    }
    return true;
}

/* `(ctfn NAME (params T...) RET (body...))`. The body text is authoritative:
 * it carries the parameter categories (`T: type`, `token`, rest refinements)
 * that the signature record cannot spell. The record is the fallback for an
 * interface whose body is missing or unparseable. */
static void fill_ctfn(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *body = tagged(rec, "body");
    const SexpNode *k;

    if (body && fill_ctfn_body(e, d, body))
        return;
    read_type_params(e, d, &d->as.fn.params, tagged(rec, "params"));
    for (k = rec->kids; k; k = k->next) {
        const char *h;

        if (k->kind != SEXP_LIST)
            continue;
        h = atom_of(k->kids);
        if (h && (strcmp(h, "params") == 0 || strcmp(h, "body") == 0))
            continue;
        d->as.fn.ret = sci_ty_from_sexp(&e->cx, k);
        break;
    }
}

static void fill_hidden_export(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *sig = tagged(rec, "sig");
    const SexpNode *cn = value_of(rec, "cname");
    const char *cname = cn ? sexp_str_data(cn, NULL) : NULL;
    /* The `ctfn` and `const` records carry the authoritative signature: a
     * `comptime fn` body rebuilds its parameters from source, so their categories
     * and AST nodes survive. When one of those records was already read,
     * `(sig...)` is only a fallback and must not replace the parameters. */
    bool have_sig = (d->kind == DK_CONST || d->kind == DK_VAR)
                        ? d->as.cnst.ty != NULL
                        : d->as.fn.params.n > 0 || d->as.fn.ret != NULL || d->as.fn.body != NULL;

    if (sig && !have_sig)
        switch (d->kind) {
        case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN: case DK_REQ_OP:
            read_type_params(e, d, &d->as.fn.params, tagged(sig, "params"));
            if (sig->kids && sig->kids->next && sig->kids->next->next)
                d->as.fn.ret = sci_ty_from_sexp(&e->cx, sig->kids->next->next);
            break;
        case DK_CONST: case DK_VAR:
            if (sig->kids && sig->kids->next)
                d->as.cnst.ty = sci_ty_from_sexp(&e->cx, sig->kids->next);
            break;
        case DK_ALIAS:
            if (sig->kids && sig->kids->next)
                d->as.alias.target = sci_ty_from_sexp(&e->cx, sig->kids->next);
            break;
        default:
            break;
        }
    /* Only a function-like item has a `cname` field; the record's spelling is
     * then what the emitter uses for the generated symbol. */
    if (cname && (d->kind == DK_FN || d->kind == DK_CTFN || d->kind == DK_METHOD ||
                  d->kind == DK_FOREIGN_FN || d->kind == DK_REQ_OP))
        d->as.fn.cname = arena_strndup(e->s->arena, cname, strlen(cname));
    d->state = DS_SIG_DONE;
}

static void fill_foreign_type(ExpCtx *e, HirDef *d, const SexpNode *rec) {
    const SexpNode *cn = value_of(rec, "cname");
    const char *s = cn ? sexp_str_data(cn, NULL) : NULL;

    if (s)
        d->as.fn.cname = arena_strndup(e->s->arena, s, strlen(s));
}

static void fill_def(ExpCtx *e, HirDef *d, const SexpNode *rec, const char *tag) {
    e->cx.params = scope_new(e->s, NULL, 2);
    if (strcmp(tag, "hidden") == 0) {
        /* no signature: the name is only there to make E204 possible */
        e->cx.params = NULL;
        return;
    }
    if (strcmp(tag, "hidden-export") == 0)
        fill_hidden_export(e, d, rec);
    else if (strcmp(tag, "ctfn") == 0)
        fill_ctfn(e, d, rec);
    else if (strcmp(tag, "struct") == 0 || strcmp(tag, "union") == 0)
        fill_agg(e, d, rec);
    else if (strcmp(tag, "enum") == 0)
        fill_enum(e, d, rec);
    else if (strcmp(tag, "alias") == 0)
        fill_alias(e, d, rec);
    else if (strcmp(tag, "fn") == 0 || strcmp(tag, "method") == 0)
        fill_fn(e, d, rec);
    else if (strcmp(tag, "foreign") == 0) {
        if (d->kind == DK_FOREIGN_TYPE)
            fill_foreign_type(e, d, rec);
        else
            fill_fn(e, d, rec);
    } else if (strcmp(tag, "const") == 0 || strcmp(tag, "var") == 0)
        fill_const(e, d, rec);
    else if (strcmp(tag, "protocol") == 0)
        fill_req(e, d, rec);
    else if (strcmp(tag, "law") == 0)
        fill_law(e, d, rec);
    if (d->state == DS_DECLARED)
        d->state = DS_SIG_DONE;
    e->cx.params = NULL;
}

/* ---- stubs ---- */

static HirDef *new_stub(ExpCtx *e, DefKind kind, Sym name, const SexpNode *rec) {
    HirDef *d = hdef_new(e->s, kind, name, pos_of(rec), e->unit);

    d->seq = ++e->seq;
    return d;
}

static void add_pub(ExpCtx *e, HirDef *d) {
    d->flags |= DF_PUB;
    if (d->kind != DK_METHOD)
        scope_declare(e->exp->pub, d);
}

/* A private name: visible in the definition-site scope for E204 and for a
 * quote of an imported `comptime fn`, never in `pub`. */
static void add_private(ExpCtx *e, HirDef *d, bool ct) {
    d->flags |= DF_HIDDEN;
    if (ct) {
        d->flags |= DF_COMPTIME_ONLY;
        defs_push(e->s, &e->exp->ctclosure, d);
    }
    defs_push(e->s, &e->exp->hidden, d);
}

/* The `(hidden NAME KIND)` record runs first and declares the private stub in
 * DEFSCOPE so a lookup can report E204. Every later record about the same
 * item — `(hidden-export...)` for its signature, `(ctfn...)` for its body,
 * `(const...)` for its type and value — must fill that same stub. Creating
 * a second one leaves the scoped stub empty, and since `sci_resolve_name`
 * searches the hidden list and the definition-site scope, the empty stub is
 * the one a consumer's quote resolves: an imported `comptime fn` then reports E601
 * ("has no implementation") and an imported constant has no value. */
static HirDef *reuse_scoped(ExpCtx *e, DefKind kind, Sym name, bool ct) {
    HirDef *ex = scope_member(e->exp->defscope, name);

    if (!ex || ex->kind != kind)
        return NULL;
    if (ct && !(ex->flags & DF_COMPTIME_ONLY)) {
        ex->flags |= DF_COMPTIME_ONLY;
        defs_push(e->s, &e->exp->ctclosure, ex);
    }
    return ex;
}


static HirDef *make_stub(ExpCtx *e, const SexpNode *rec, const char *tag) {
    bool pub = has_atom(rec, "pub");
    DefKind kind;
    HirDef *d;

    if (strcmp(tag, "hidden") == 0 || strcmp(tag, "hidden-export") == 0) {
        const SexpNode *nm = rec->kids ? rec->kids->next : NULL;

        kind = kind_from(atom_of(nm ? nm->next : NULL));
        /* An import alias is not a declaration: item 2 restores it from
           @imports with its module pointer. Leaving a null stub here would
           shadow that alias in the definition-site scope. */
        if (kind == DK_MODULE)
            return NULL;
        if (strcmp(tag, "hidden-export") == 0) {
            HirDef *ex = reuse_scoped(e, kind, rec_sym(e, rec), false);

            if (ex)
                return ex;
        }
        d = new_stub(e, kind, rec_sym(e, rec), rec);
        add_private(e, d, false);
        scope_declare(e->exp->defscope, d);
        return d;
    }
    if (strcmp(tag, "implement") == 0)
        return NULL;
    if (strcmp(tag, "foreign") == 0)
        kind = atom_is(rec->kids ? rec->kids->next : NULL, "type") ? DK_FOREIGN_TYPE : DK_FOREIGN_FN;
    else if (strcmp(tag, "ctfn") == 0)
        kind = DK_CTFN;
    else if (strcmp(tag, "const") == 0)
        kind = DK_CONST;
    else if (strcmp(tag, "var") == 0)
        kind = DK_VAR;
    else
        kind = kind_from(tag);

    if (strcmp(tag, "ctfn") == 0 || strcmp(tag, "const") == 0 || strcmp(tag, "var") == 0) {
        d = reuse_scoped(e, kind, rec_sym(e, rec), true);
        if (d) {
            if (pub)
                add_pub(e, d);
            return d;
        }
        d = new_stub(e, kind, rec_sym(e, rec), rec);
        if (pub)
            add_pub(e, d);
        else
            add_private(e, d, true);
        scope_declare(e->exp->defscope, d);
        return d;
    }
    if (!pub)
        return NULL;            /* implements, private laws: not nameable */
    d = new_stub(e, kind, rec_sym(e, rec), rec);
    if (d->kind == DK_FOREIGN_FN || d->kind == DK_FOREIGN_TYPE)
        d->flags |= DF_FOREIGN;
    add_pub(e, d);
    if (d->kind != DK_METHOD)
        scope_declare(e->exp->defscope, d);
    return d;
}

Exports *exports_from_sci(Sema *s, Module *mod, const Sci *sc) {
    ExpCtx e;
    const SexpSection *sec;
    const SexpNode *rec;
    HirDef **stub;
    uint32_t nrec = 0, i = 0;
    Exports *exp;

    if (!s || !mod || !sc || !sc->doc)
        return NULL;

    exp = arena_alloc(s->arena, sizeof *exp);
    memset(exp, 0, sizeof *exp);
    exp->pub = scope_new(s, NULL, 1);
    exp->defscope = scope_new(s, NULL, 1);

    memset(&e, 0, sizeof e);
    e.s = s;
    e.mod = mod;
    e.exp = exp;
    e.cx.s = s;
    e.cx.a = s->arena;
    e.cx.mod = mod;
    e.cx.d = NULL;
    e.cx.file = 0;
    e.unit = arena_alloc(s->arena, sizeof *e.unit);
    e.unit->mod = mod;
    e.unit->provided = mod->provided;
    e.unit->scope = exp->defscope;
    exp->defscope->unit = e.unit;
    exp->pub->unit = e.unit;

    sec = sexp_section_find(sc->doc, SCI_SECTION_DECLS);
    if (sec && sec->form && sec->form->kids)
        for (rec = sec->form->kids->next; rec; rec = rec->next)
            if (rec->kind == SEXP_LIST)
                nrec++;
    stub = arena_alloc(s->arena, (nrec ? nrec : 1) * sizeof *stub);
    mod->exp = exp;
    if (!sec || !sec->form || !sec->form->kids)
        return exp;

    for (rec = sec->form->kids->next; rec; rec = rec->next) {
        const char *tag = rec->kind == SEXP_LIST ? atom_of(rec->kids) : NULL;

        if (!tag)
            continue;
        stub[i++] = make_stub(&e, rec, tag);
    }

    /* item 2: expose defining-unit import aliases (`DK_MODULE`) in
       `exp->defscope` so imported `comptime fn` bodies rebuilt by `fill_ctfn`
       can resolve qualified calls like `m.type_name(...)`. */
    if (mod->unit && mod->unit->scope) {
        for (uint32_t k = 0; k < mod->unit->scope->n; k++) {
            HirDef *md = mod->unit->scope->v[k];

            if (md && md->kind == DK_MODULE && md->name &&
                !scope_lookup(exp->defscope, md->name, 0, UINT32_MAX))
                scope_declare(exp->defscope, md);
        }
    } else {
        const SexpSection *isec = sexp_section_find(sc->doc, SCI_SECTION_IMPORTS);

        if (isec && isec->form && isec->form->kids) {
            for (const SexpNode *ir = isec->form->kids->next; ir; ir = ir->next) {
                const SexpNode *w = sexp_child(ir, 1);
                const SexpNode *form = sexp_child(ir, 2);
                const SexpNode *al = value_of(ir, "alias");
                const char *aname = al ? atom_of(al) : NULL;
                const char *written = w ? sexp_str_data(w, NULL) : NULL;
                bool quoted = form && atom_is(form, "quoted");
                ModSearch ms;
                ModFind mf;
                Sym asym;
                Module *im;
                HirDef *md;
                char dirbuf[512];
                const char *from_dir = NULL;

                if (!written || !aname || strcmp(aname, "none") == 0)
                    continue;
                asym = intern(s->in, aname, strlen(aname));
                if (scope_lookup(exp->defscope, asym, 0, UINT32_MAX))
                    continue;
                if (mod->real) {
                    const char *sl = strrchr(mod->real, '/');
                    if (sl && (size_t)(sl - mod->real) < sizeof dirbuf) {
                        size_t dlen = (size_t)(sl - mod->real);
                        memcpy(dirbuf, mod->real, dlen);
                        dirbuf[dlen] = '\0';
                        from_dir = dirbuf;
                    }
                }
                memset(&ms, 0, sizeof ms);
                if (modules_search(s, from_dir, written, quoted ? 1 : 0, &ms) != 0)
                    continue;
                memset(&mf, 0, sizeof mf);
                mf.path = ms.path;
                mf.real = ms.real;
                mf.root = ms.root;
                mf.rel = ms.rel;
                im = modules_load(s, &mf, (Pos){ 0, 0 });
                if (!im)
                    continue;
                if (modules_import(s, e.unit, im, asym, false, (Pos){ 0, 0 }) != 0)
                    continue;
                md = hdef_new(s, DK_MODULE, asym, (Pos){ 0, 0 }, e.unit);
                md->as.mod.mod = im;
                md->as.mod.exp = im->exp;
                scope_declare(exp->defscope, md);
            }
        }
    }

    i = 0;
    for (rec = sec->form->kids->next; rec; rec = rec->next) {
        const char *tag = rec->kind == SEXP_LIST ? atom_of(rec->kids) : NULL;

        if (!tag)
            continue;
        if (stub[i])
            fill_def(&e, stub[i], rec, tag);
        i++;
    }

    /* The stub unit's item list is what a method lookup walks
       (method.c:inherent_on reads decl->unit->items for a method of the
       receiver's type). Without this every method of an imported type was
       E200 even though its record is in the interface. */
    if (i) {
        e.unit->items.v = arena_alloc(s->arena, i * sizeof *e.unit->items.v);
        e.unit->items.n = 0;
        for (uint32_t k = 0; k < i; k++)
            if (stub[k])
                e.unit->items.v[e.unit->items.n++] = stub[k];
    }

    return exp;
}
