#include "sci_int.h"
#include "sci_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#include "driver/build_id.h"
#include "fsutil.h"
#include "interface.h"
#include "sci_sections.h"
#include "scope.h"
#include "sema/prelude.h"
#include "resolve.h"
#include "dropck.h"
#include "syntax/ast.h"
#include "ct/embed.h"   /* EmbedRec fields (Q155) */

typedef struct {
    Sema *s;
    Arena *a;
    SciCtx cx;
} W;

typedef struct {
    Arena *a;
    SexpNode **v;
    size_t n, cap;
} Sn;

static void sn_init(Sn *b, Arena *a) {
    b->a = a;
    b->v = NULL;
    b->n = 0;
    b->cap = 0;
}

static void sn_push(Sn *b, SexpNode *x) {
    if (b->n == b->cap) {
        size_t cap = b->cap ? b->cap * 2 : 8;
        SexpNode **v = arena_alloc(b->a, cap * sizeof *v);

        if (b->n)
            memcpy(v, b->v, b->n * sizeof *v);
        b->v = v;
        b->cap = cap;
    }
    b->v[b->n++] = x;
}

static SexpNode *sn_done(Sn *b) {
    return sexp_make_list(b->a, b->v, b->n);
}

static SexpNode *atom(W *w, const char *s) {
    return sexp_make_atom(w->a, s);
}

static SexpNode *str(W *w, const char *s) {
    return sexp_make_string(w->a, s ? s : "", s ? strlen(s) : 0);
}

static SexpNode *u64(W *w, uint64_t v) {
    char buf[24];

    snprintf(buf, sizeof buf, "%llu", (unsigned long long)v);
    return atom(w, buf);
}

static SexpNode *bool_atom(W *w, bool v) {
    return atom(w, v ? "yes" : "no");
}

static SexpNode *sym(W *w, Sym s) {
    const char *p = intern_str(w->s->in, s, NULL);

    return atom(w, p ? p : "?");
}

static SexpNode *pair(W *w, const char *tag, SexpNode *x) {
    SexpNode *v[2];

    v[0] = atom(w, tag);
    v[1] = x;
    return sexp_make_list(w->a, v, 2);
}


static void no_typeof(Arena *a, SexpNode *n) {
    SexpNode *k;

    if (!n || n->kind != SEXP_LIST)
        return;
    for (k = n->kids; k; k = k->next) {
        if (k->kind == SEXP_LIST && sexp_is_atom(k->kids, "typeof")) {
            SexpNode *e = sexp_make_atom(a, "err");

            k->kind = SEXP_LIST;
            k->kids = e;
            k->text = NULL;
            k->len = 0;
        } else {
            no_typeof(a, k);
        }
    }
}

static SexpNode *ty(W *w, const HirTy *t) {
    SexpNode *n = sci_ty_to_sexp(&w->cx, t);

    no_typeof(w->a, n);
    return n;
}

static SexpNode *term(W *w, const HirExpr *e) {
    return sci_term_to_sexp(&w->cx, e);
}

static const char *def_name(W *w, const HirDef *d) {
    const char *p;

    if (!d || !d->name)
        return "?";
    p = intern_str(w->s->in, d->name, NULL);
    return p ? p : "?";
}

static SexpNode *def_ref(W *w, const HirDef *d) {
    SexpNode *v[3];

    if (!d)
        return atom(w, "_");
    v[0] = atom(w, "ref");
    v[1] = str(w, sci_module_rel(d->unit ? d->unit->mod : NULL));
    v[2] = sym(w, d->name);
    return sexp_make_list(w->a, v, 3);
}

static const char *kind_name(DefKind k) {
    switch (k) {
    case DK_PRIM: return "prim";
    case DK_CTOR: return "ctor";
    case DK_STRUCT: return "struct";
    case DK_ENUM: return "enum";
    case DK_UNION: return "union";
    case DK_ALIAS: return "alias";
    case DK_VARIANT: return "variant";
    case DK_FIELD: return "field";
    case DK_FN: return "fn";
    case DK_CTFN: return "ctfn";
    case DK_METHOD: return "method";
    case DK_FOREIGN_FN: return "foreign-fn";
    case DK_FOREIGN_TYPE: return "foreign-type";
    case DK_CONST: return "const";
    case DK_VAR: return "var";
    case DK_REQ: return "protocol";
    case DK_REQ_OP: return "req-op";
    case DK_SATISFY: return "implement";
    case DK_LAW: return "law";
    case DK_TEST: return "test";
    case DK_MODULE: return "module";
    case DK_LOCAL: return "local";
    case DK_PARAM: return "param";
    case DK_TPARAM: return "tparam";
    case DK_CPARAM: return "cparam";
    case DK_LPARAM: return "lparam";
    case DK_LABEL: return "label";
    default: return "none";
    }
}

static SexpNode *pragmas_rec(W *w, uint32_t p, uint64_t align) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "pragmas"));
    if (p & PR_PACKED)
        sn_push(&b, atom(w, "packed"));
    if (p & PR_ALIGN || align) {
        SexpNode *v[2];

        v[0] = atom(w, "align");
        v[1] = u64(w, align);
        sn_push(&b, sexp_make_list(w->a, v, 2));
    }
    if (p & PR_NON_EXHAUSTIVE)
        sn_push(&b, atom(w, "non-exhaustive"));
    if (p & PR_NO_COPY)
        sn_push(&b, atom(w, "no-copy"));
    if (p & PR_MUST_CONSUME)
        sn_push(&b, atom(w, "must-consume"));
    if (p & PR_COMPTIME_TYPE_ARGS)
        sn_push(&b, atom(w, "comptime-type-args"));
    if (p & PR_DYNAMIC)
        sn_push(&b, atom(w, "dynamic"));
    return sn_done(&b);
}

static SexpNode *generics_rec(W *w, const HirGenerics *g) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "generics"));
    for (uint32_t i = 0; g && i < g->params.n; i++) {
        HirDef *p = g->params.v[i];
        SexpNode *v[3];
        const char *tag = kind_name(p->kind);

        v[0] = atom(w, tag);
        v[1] = sym(w, p->name);
        if (p->as.local.ty) {
            v[2] = ty(w, p->as.local.ty);
            sn_push(&b, sexp_make_list(w->a, v, 3));
        } else {
            sn_push(&b, sexp_make_list(w->a, v, 2));
        }
    }
    return sn_done(&b);
}

static SexpNode *where_rec(W *w, const HirGenerics *g) {
    Sn b;

    if (!g || !g->nwhere)
        return NULL;
    sn_init(&b, w->a);
    sn_push(&b, atom(w, "where"));
    for (uint32_t i = 0; i < g->nwhere; i++) {
        Sn c;

        sn_init(&c, w->a);
        sn_push(&c, atom(w, "req"));
        sn_push(&c, def_ref(w, g->where[i].req));
        for (uint32_t k = 0; k < g->where[i].args.n; k++)
            sn_push(&c, ty(w, g->where[i].args.v[k]));
        sn_push(&b, sn_done(&c));
    }
    return sn_done(&b);
}

/* ---- source items: the AST fallback (generics SW-1) ----
   sema builds the generics of aggregates/functions from source, but never
   their `where` clauses, and for a protocol it builds neither its
   parameters, its `where`, its prerequisites nor its operations: those live
   only in the AST for the unit being compiled (gen_hir.h records the
   asymmetry, collect_gen.c/collect_req.c read the AST). Serialising the HIR
   fields alone therefore wrote every source protocol as
   `(protocol Q (generics) (prereq))` and dropped every source `where`.
   The helpers below read the same AST through the same resolve/elaborate
   calls collect_* uses, so the records carry the real data across the unit
   boundary. */

static HirScope *item_scope(W *w, const HirDef *d) {
    return scope_new(w->s, (d && d->unit) ? d->unit->scope : NULL, 2);
}

static void declare_params(HirScope *sc, const HirGenerics *g) {
    for (uint32_t i = 0; g && i < g->params.n; i++)
        if (g->params.v[i])
            scope_declare(sc, g->params.v[i]);
}

/* The scope a source item's `where` clause is resolved in: its unit scope
   plus its parameter declarations (head generics and, for a function, the
   `T: type`/`const`/lifetime parameters written in its parameter list). */
static HirScope *where_scope(W *w, const HirDef *d) {
    HirScope *sc = item_scope(w, d);

    switch (d->kind) {
    case DK_STRUCT: case DK_UNION: declare_params(sc, &d->as.agg.gen); break;
    case DK_ENUM: declare_params(sc, &d->as.en.gen); break;
    case DK_ALIAS: declare_params(sc, &d->as.alias.gen); break;
    case DK_FN: case DK_CTFN: case DK_METHOD: case DK_FOREIGN_FN:
        declare_params(sc, &d->as.fn.gen);
        for (uint32_t i = 0; i < d->as.fn.params.n; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (p && (p->kind == DK_TPARAM || p->kind == DK_CPARAM || p->kind == DK_LPARAM))
                scope_declare(sc, p);
        }
        break;
    case DK_REQ: declare_params(sc, &d->as.req.gen); break;
    default: break;
    }
    return sc;
}

static HirTy *ast_arg_type(W *w, HirScope *sc, const Node *an) {
    ResolvedPath rp;
    HirTy *t;

    if (!an)
        return NULL;
    if (an->kind == NK_IDENT) {
        /* `T: R` is stored as `R(T)` with a bare identifier argument, which
           hir_type does not accept; resolve it the way collect_ast_type does. */
        if (resolve_path(w->s, sc, UINT32_MAX, an, &rp) != 0 || !rp.def)
            return NULL;
        t = hty_new(w->s, HT_NAME, node_pos(an));
        t->def = rp.def;
        return t;
    }
    return hir_type(w->s, sc, an);
}

/* One HirConstraint per resolvable `R(A1..An)` of a source `where` clause. */
static uint32_t ast_constraints(W *w, HirScope *sc, const Node *where,
                                struct HirConstraint **out) {
    struct HirConstraint *cs = NULL;
    uint32_t n = 0, i;

    *out = NULL;
    if (!where || where->kind != NK_WHERE)
        return 0;
    for (i = 0; i < where->list.n; i++) {
        const Node *c = where->list.v[i];
        ResolvedPath rp;
        struct HirConstraint *grown;
        uint32_t k;

        if (!c || c->kind != NK_CONSTRAINT || !c->a)
            continue;
        if (resolve_path(w->s, sc, UINT32_MAX, c->a, &rp) != 0 || !rp.def)
            continue;
        if (rp.def->kind != DK_REQ)
            continue;                  /* declaration rules report this */
        grown = arena_alloc(w->a, (n + 1) * sizeof *grown);
        if (n)
            memcpy(grown, cs, n * sizeof *grown);
        cs = grown;
        memset(&cs[n], 0, sizeof cs[n]);
        cs[n].req = rp.def;
        cs[n].pos = node_pos(c);
        if (c->list.n) {
            HirTy **args = arena_alloc(w->s->arena, c->list.n * sizeof *args);
            uint32_t na = 0;

            for (k = 0; k < c->list.n; k++) {
                HirTy *t = ast_arg_type(w, sc, c->list.v[k]);

                if (t)
                    args[na++] = t;
            }
            cs[n].args.v = args;
            cs[n].args.n = na;
        }
        n++;
    }
    *out = cs;
    return n;
}

static SexpNode *constraints_where_rec(W *w, struct HirConstraint *cs, uint32_t n) {
    HirGenerics g;

    memset(&g, 0, sizeof g);
    g.where = cs;
    g.nwhere = n;
    return where_rec(w, &g);
}

static SexpNode *constraints_prereq_rec(W *w, struct HirConstraint *cs, uint32_t n) {
    Sn pr;

    sn_init(&pr, w->a);
    sn_push(&pr, atom(w, "prereq"));
    for (uint32_t i = 0; i < n; i++) {
        HirTy *t = hty_new(w->s, HT_NAME, cs[i].pos);

        t->def = cs[i].req;
        t->args = cs[i].args;
        sn_push(&pr, ty(w, t));
    }
    return sn_done(&pr);
}

/* The `(generics...)` record of a source protocol, whose parameters sema
   does not build. The synthetic defs are declared in `sc` so the `where`
   clause and operation signatures resolve `T`. */
static SexpNode *ast_req_generics(W *w, const Node *gen, HirScope *sc, HirGenerics *out) {
    const Node **gn;
    uint32_t n, i;

    memset(out, 0, sizeof *out);
    if (!gen || gen->kind != NK_GENERICS || !gen->list.n)
        return generics_rec(w, out);
    n = gen->list.n;
    out->params.v = arena_alloc(w->a, n * sizeof *out->params.v);
    gn = arena_alloc(w->a, n * sizeof *gn);
    for (i = 0; i < n; i++) {
        const Node *gp = gen->list.v[i];
        DefKind k;
        HirDef *gd;

        if (!gp || gp->kind != NK_GPARAM)
            continue;
        k = gp->aux == GP_CONST ? DK_CPARAM
          : gp->aux == GP_LIFETIME ? DK_LPARAM : DK_TPARAM;
        gd = hdef_new(w->s, k, gp->name, node_pos(gp), sc->unit);
        if (gp->flags & NF_OUT)
            gd->flags |= DF_OUT;
        scope_declare(sc, gd);
        gn[out->params.n] = gp;
        out->params.v[out->params.n++] = gd;
    }
    for (i = 0; i < out->params.n; i++) {
        HirDef *gd = out->params.v[i];

        if (gd->kind == DK_CPARAM && gn[i]->a)
            gd->as.local.ty = hir_type(w->s, sc, gn[i]->a);
    }
    return generics_rec(w, out);
}

static SexpNode *named_def1(W *w, const char *tag, Sym name, const char *kind) {
    SexpNode *v[3];

    v[0] = atom(w, tag);
    v[1] = sym(w, name);
    v[2] = atom(w, kind);
    return sexp_make_list(w->a, v, 3);
}

static SexpNode *field_rec(W *w, const HirDef *f) {
    SexpNode *v[5];
    uint32_t n = 0;

    v[n++] = atom(w, "field");
    if (f->flags & DF_PUB)
        v[n++] = atom(w, "pub");
    v[n++] = sym(w, f->name);
    v[n++] = pair(w, "ty", ty(w, f->as.field.ty));
    if (f->as.field.default_expr)
        v[n++] = pair(w, "default", term(w, f->as.field.default_expr));
    return sexp_make_list(w->a, v, n);
}

static SexpNode *variant_rec(W *w, const HirDef *v) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "variant"));
    sn_push(&b, sym(w, v->name));
    {
        Sn pl;

        sn_init(&pl, w->a);
        sn_push(&pl, atom(w, "payload"));
        for (uint32_t i = 0; i < v->as.variant.payload.n; i++)
            sn_push(&pl, ty(w, v->as.variant.payload.v[i]));
        sn_push(&b, sn_done(&pl));
    }
    if (v->as.variant.has_disc)
        sn_push(&b, pair(w, "value", u64(w, v->as.variant.disc)));
    else if (v->as.variant.value)
        sn_push(&b, pair(w, "expr", term(w, v->as.variant.value)));
    return sn_done(&b);
}

static SexpNode *agg_rec(W *w, const HirDef *d, const char *tag) {
    Sn b;
    SexpNode *wh;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, tag));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    sn_push(&b, pragmas_rec(w, d->as.agg.pragmas, d->as.agg.align));
    sn_push(&b, generics_rec(w, &d->as.agg.gen));
    if (d->ast && (d->ast->kind == NK_STRUCT || d->ast->kind == NK_UNION)) {
        HirScope *sc = where_scope(w, d);
        struct HirConstraint *cs = NULL;
        uint32_t n = ast_constraints(w, sc, d->ast->b, &cs);

        if ((wh = constraints_where_rec(w, cs, n)) != NULL)
            sn_push(&b, wh);
    } else if ((wh = where_rec(w, &d->as.agg.gen)) != NULL) {
        sn_push(&b, wh);
    }
    for (uint32_t i = 0; i < d->as.agg.fields.n; i++)
        sn_push(&b, field_rec(w, d->as.agg.fields.v[i]));
    return sn_done(&b);
}

static SexpNode *enum_rec(W *w, const HirDef *d) {
    Sn b;
    SexpNode *wh;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "enum"));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    if (d->as.en.underlying)
        sn_push(&b, pair(w, "underlying", ty(w, d->as.en.underlying)));
    sn_push(&b, pragmas_rec(w, d->as.en.pragmas, 0));
    sn_push(&b, generics_rec(w, &d->as.en.gen));
    if (d->ast && d->ast->kind == NK_ENUM) {
        HirScope *sc = where_scope(w, d);
        struct HirConstraint *cs = NULL;
        uint32_t n = ast_constraints(w, sc, d->ast->b, &cs);

        if ((wh = constraints_where_rec(w, cs, n)) != NULL)
            sn_push(&b, wh);
    } else if ((wh = where_rec(w, &d->as.en.gen)) != NULL) {
        sn_push(&b, wh);
    }
    for (uint32_t i = 0; i < d->as.en.variants.n; i++)
        sn_push(&b, variant_rec(w, d->as.en.variants.v[i]));
    return sn_done(&b);
}

static SexpNode *alias_rec(W *w, const HirDef *d) {
    Sn b;
    SexpNode *wh;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "alias"));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    sn_push(&b, generics_rec(w, &d->as.alias.gen));
    if ((wh = where_rec(w, &d->as.alias.gen)) != NULL)
        sn_push(&b, wh);
    sn_push(&b, pair(w, "target", ty(w, d->as.alias.target)));
    return sn_done(&b);
}

/* A function's parameter list. A type, const or lifetime parameter written
   in the list keeps its kind with the `(tparam NAME)`, `(cparam NAME TY)` and
   `(lparam NAME)` entries `sci_write_ct.c` already uses for a comptime fn;
   writing them as `(param NAME _)` turned them into value parameters on
   import, so no generic function could be called across a unit boundary
   (SW-1 case e). */
static SexpNode *params_rec(W *w, const HirDefs *ps) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "params"));
    for (uint32_t i = 0; i < ps->n; i++) {
        HirDef *p = ps->v[i];
        Sn x;

        sn_init(&x, w->a);
        if (p->kind == DK_TPARAM) {
            sn_push(&x, atom(w, "tparam"));
            sn_push(&x, sym(w, p->name));
            if (p->as.local.ty)
                sn_push(&x, ty(w, p->as.local.ty));
            sn_push(&b, sn_done(&x));
            continue;
        }
        if (p->kind == DK_CPARAM) {
            sn_push(&x, atom(w, "cparam"));
            sn_push(&x, sym(w, p->name));
            sn_push(&x, ty(w, p->as.local.ty));
            sn_push(&b, sn_done(&x));
            continue;
        }
        if (p->kind == DK_LPARAM) {
            sn_push(&x, atom(w, "lparam"));
            sn_push(&x, sym(w, p->name));
            sn_push(&b, sn_done(&x));
            continue;
        }
        sn_push(&x, atom(w, "param"));
        if (p->flags & DF_REST)
            sn_push(&x, atom(w, "rest"));
        sn_push(&x, sym(w, p->name));
        sn_push(&x, ty(w, p->as.local.ty));
        if (p->flags & DF_MUTABLE)
            sn_push(&x, atom(w, "var"));
        sn_push(&b, sn_done(&x));
    }
    return sn_done(&b);
}

static SexpNode *fn_flags(const HirDef *d, W *w) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "flags"));
    if (d->flags & DF_UNSAFE)
        sn_push(&b, atom(w, "unsafe"));
    if (d->flags & DF_DIVERGES)
        sn_push(&b, atom(w, "diverges"));
    if (d->flags & DF_INTRINSIC)
        sn_push(&b, atom(w, "intrinsic"));
    if (d->attrs.flags & PA_INLINE)
        sn_push(&b, atom(w, "inline"));
    return sn_done(&b);
}

static SexpNode *fn_rec(W *w, const HirDef *d, const char *tag) {
    Sn b;
    SexpNode *wh;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, tag));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    /* A method's `self_ty` is set when its signature is elaborated, which has
       not happened yet when `ensure_current` writes the interface (it runs
       after `unit_process`, before typeck). Derive it from the type head of the
       declaration the way sig.c does, so an imported method still names its
       type (: `err.Errno.current` was E200 across units). */
    {
        const HirDef *self_ty = d->as.fn.self_ty;

        if (!self_ty && d->kind == DK_METHOD && d->ast &&
            d->ast->kind == NK_FN && d->ast->a &&
            d->ast->a->kind == NK_TYPE_HEAD) {
            Sym tn = d->ast->a->name;
            const HirDef *td = (d->unit && d->unit->scope)
                                   ? scope_member(d->unit->scope, tn)
                                   : NULL;

            if (!td && w->s)
                td = prelude_prim(w->s, tn);
            self_ty = td;
        }
        if (self_ty)
            sn_push(&b, pair(w, "self", def_ref(w, self_ty)));
    }
    sn_push(&b, generics_rec(w, &d->as.fn.gen));
    if (d->ast && d->ast->kind == NK_FN) {
        HirScope *sc = where_scope(w, d);
        struct HirConstraint *cs = NULL;
        uint32_t n = ast_constraints(w, sc, d->ast->d, &cs);

        if ((wh = constraints_where_rec(w, cs, n)) != NULL)
            sn_push(&b, wh);
    } else if ((wh = where_rec(w, &d->as.fn.gen)) != NULL) {
        sn_push(&b, wh);
    }
    sn_push(&b, params_rec(w, &d->as.fn.params));
    sn_push(&b, pair(w, "ret", ty(w, d->as.fn.ret)));
    sn_push(&b, fn_flags(d, w));
    if (d->as.fn.cname)
        sn_push(&b, pair(w, "cname", str(w, d->as.fn.cname)));
    return sn_done(&b);
}

static SexpNode *foreign_rec(W *w, const HirDef *d) {
    if (d->kind == DK_FOREIGN_TYPE) {
        Sn b;

        sn_init(&b, w->a);
        sn_push(&b, atom(w, "foreign"));
        sn_push(&b, atom(w, "type"));
        if (d->flags & DF_PUB)
            sn_push(&b, atom(w, "pub"));
        sn_push(&b, sym(w, d->name));
        sn_push(&b, pair(w, "cname", str(w, def_name(w, d))));
        return sn_done(&b);
    }
    return fn_rec(w, d, "foreign");
}

static SexpNode *const_rec(W *w, const HirDef *d) {
    Sn b;
    SexpNode *val;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, d->kind == DK_VAR ? "var" : "const"));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    sn_push(&b, pair(w, "ty", ty(w, d->as.cnst.ty)));
    sn_push(&b, pair(w, "init", term(w, d->as.cnst.init)));
    /* A public constant's compile-time value belongs in the interface too:
       consumers fold it instead of re-evaluating a module-private initializer. */
    val = sci_const_val_record(&w->cx, (HirDef *)d);
    if (val)
        sn_push(&b, val);
    return sn_done(&b);
}

static void named_defs(Sn *b, W *w, const char *tag, const HirDefs *ds) {
    for (uint32_t i = 0; i < ds->n; i++) {
        SexpNode *v[3];

        v[0] = atom(w, tag);
        v[1] = sym(w, ds->v[i]->name);
        v[2] = atom(w, kind_name(ds->v[i]->kind));
        sn_push(b, sexp_make_list(w->a, v, 3));
    }
}

/* One operation of a source protocol, with its signature so an imported
   protocol's operations can be typed (item 5). The
   signature is built from the AST the way the check builds the unit's own:
   `sc` already declares the protocol's parameters. The record keeps the
   leading `(op NAME req-op...)` shape so a reader of the old form still
   finds the name and kind. */
static SexpNode *req_op_rec(W *w, HirScope *sc, const Node *m) {
    Sn b;
    HirDef *od;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "op"));
    sn_push(&b, sym(w, m->name));
    sn_push(&b, atom(w, "req-op"));
    od = hir_fn(w->s, sc, m);
    if (od) {
        SexpNode *gen = generics_rec(w, &od->as.fn.gen);
        SexpNode *wh = NULL;

        /* generics D05: the operation's own `where` (Q175, e.g. `Hash.hash`'s
           `where Hasher(H)`). sema leaves a function's where clause in the AST
           (node field.d), so it is read from there with a scope that also
           holds the operation's own parameters. */
        {
            HirScope *opsc = scope_new(w->s, sc, 2);
            struct HirConstraint *ocs = NULL;
            uint32_t noc, gi;

            /* hir_fn keeps a function's parameter-list generics (`fn
               hash(H: type,...)`) as generic-kind entries of as.fn.params. */
            for (gi = 0; gi < od->as.fn.params.n; gi++) {
                HirDef *gp = od->as.fn.params.v[gi];

                if (gp && (gp->kind == DK_TPARAM || gp->kind == DK_CPARAM ||
                           gp->kind == DK_LPARAM))
                    scope_declare(opsc, gp);
            }
            noc = ast_constraints(w, opsc, m->d, &ocs);
            wh = constraints_where_rec(w, ocs, noc);
        }
        sn_push(&b, gen);
        if (wh)
            sn_push(&b, wh);
        sn_push(&b, params_rec(w, &od->as.fn.params));
        sn_push(&b, pair(w, "ret", ty(w, od->as.fn.ret)));
        sn_push(&b, fn_flags(od, w));
    }
    return sn_done(&b);
}

/* the `out` parameter mask of a protocol - bit i set for the
   parameter at position i declared `out` (the trailing output parameters of
   `protocol R(In..., out Out...)`). Recorded in the interface so an
   importing unit keeps the functional dependency and coherence rule H.2. */
static SexpNode *req_out_mask_rec(W *w, const HirGenerics *g) {
    uint64_t mask = 0;
    uint32_t i;

    for (i = 0; g && i < g->params.n && i < 64; i++)
        if (g->params.v[i] && (g->params.v[i]->flags & DF_OUT))
            mask |= (uint64_t)1 << i;
    if (!mask)
        return NULL;
    {
        SexpNode *v[2];

        v[0] = atom(w, "out");
        v[1] = u64(w, mask);
        return sexp_make_list(w->a, v, 2);
    }
}

static SexpNode *requirement_rec(W *w, const HirDef *d) {
    Sn b;
    SexpNode *wh, *om;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "protocol"));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    if (d->ast && d->ast->kind == NK_REQUIREMENT) {
        /* A source protocol keeps its parameters, `where`, prerequisites,
           operations and laws only in the AST (hir_build_item.c:283). */
        const Node *ast = d->ast;
        HirScope *sc = item_scope(w, d);
        HirGenerics hg;
        struct HirConstraint *cs = NULL;
        SexpNode *om;
        uint32_t n, i;

        sn_push(&b, ast_req_generics(w, ast->a, sc, &hg));
        if ((om = req_out_mask_rec(w, &hg)) != NULL)
            sn_push(&b, om);
        n = ast_constraints(w, sc, ast->b, &cs);
        if ((wh = constraints_where_rec(w, cs, n)) != NULL)
            sn_push(&b, wh);
        sn_push(&b, constraints_prereq_rec(w, cs, n));
        for (i = 0; i < ast->list.n; i++) {
            const Node *m = ast->list.v[i];

            if (!m)
                continue;
            if (m->kind == NK_FN)
                sn_push(&b, req_op_rec(w, sc, m));
            else if (m->kind == NK_LAW)
                sn_push(&b, named_def1(w, "law", m->name, "law"));
        }
        return sn_done(&b);
    }
    sn_push(&b, generics_rec(w, &d->as.req.gen));
    if ((om = req_out_mask_rec(w, &d->as.req.gen)) != NULL)
        sn_push(&b, om);
    if ((wh = where_rec(w, &d->as.req.gen)) != NULL)
        sn_push(&b, wh);
    {
        Sn pr;

        sn_init(&pr, w->a);
        sn_push(&pr, atom(w, "prereq"));
        for (uint32_t i = 0; i < d->as.req.prereqs.n; i++)
            sn_push(&pr, ty(w, d->as.req.prereqs.v[i]));
        sn_push(&b, sn_done(&pr));
    }
    named_defs(&b, w, "op", &d->as.req.ops);
    named_defs(&b, w, "law", &d->as.req.laws);
    return sn_done(&b);
}

static SexpNode *satisfy_rec(W *w, const HirDef *d) {
    Sn b;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "implement"));
    sn_push(&b, pair(w, "req", def_ref(w, d->as.sat.req)));
    {
        Sn ar;

        sn_init(&ar, w->a);
        sn_push(&ar, atom(w, "args"));
        for (uint32_t i = 0; i < d->as.sat.args.n; i++)
            sn_push(&ar, ty(w, d->as.sat.args.v[i]));
        sn_push(&b, sn_done(&ar));
    }
    sn_push(&b, generics_rec(w, &d->as.sat.gen));
    {
        /* (Q192/Q207): the may_dangle bitmask of a Drop implementation,
           computed from the AST so it is written even by the pre-generics
           interface path (ensure_current). Absent means zero: every
           parameter is used on drop, which is sound. */
        uint32_t md = dropck_may_dangle_mask(w->s, d);

        if (md) {
            char mb[16];
            Sn m;

            snprintf(mb, sizeof mb, "%u", (unsigned)md);
            sn_init(&m, w->a);
            sn_push(&m, atom(w, "may-dangle"));
            sn_push(&m, atom(w, mb));
            sn_push(&b, sn_done(&m));
        }
    }
    named_defs(&b, w, "op", &d->as.sat.ops);
    named_defs(&b, w, "law", &d->as.sat.laws);
    return sn_done(&b);
}

static SexpNode *law_rec(W *w, const HirDef *d) {
    Sn b;
    SexpNode *wh;

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "law"));
    if (d->flags & DF_PUB)
        sn_push(&b, atom(w, "pub"));
    sn_push(&b, sym(w, d->name));
    sn_push(&b, generics_rec(w, &d->as.law.gen));
    if ((wh = where_rec(w, &d->as.law.gen)) != NULL)
        sn_push(&b, wh);
    sn_push(&b, pair(w, "mode", d->as.law.mode ? sym(w, d->as.law.mode) : atom(w, "open")));
    return sn_done(&b);
}

/* A ctfn (body, closure, hidden exports) belongs to `sci_write_ct.c`. */
static SexpNode *decl_rec(W *w, const HirDef *d) {
    switch (d->kind) {
    case DK_STRUCT: return agg_rec(w, d, "struct");
    case DK_UNION: return agg_rec(w, d, "union");
    case DK_ENUM: return enum_rec(w, d);
    case DK_ALIAS: return alias_rec(w, d);
    case DK_FN: return fn_rec(w, d, "fn");
    case DK_METHOD: return fn_rec(w, d, "method");
    case DK_FOREIGN_FN:
    case DK_FOREIGN_TYPE: return foreign_rec(w, d);
    case DK_CONST:
    case DK_VAR: return const_rec(w, d);
    case DK_REQ: return requirement_rec(w, d);
    case DK_SATISFY: return satisfy_rec(w, d);
    case DK_LAW: return law_rec(w, d);
    case DK_REQ_OP: {
        SexpNode *v[3];

        v[0] = atom(w, "req-op");
        v[1] = sym(w, d->name);
        v[2] = atom(w, kind_name(d->kind));
        return sexp_make_list(w->a, v, 3);
    }
    default:
        return NULL;
    }
}

static SexpNode *hidden_rec(W *w, const HirDef *d) {
    SexpNode *v[3];

    v[0] = atom(w, "hidden");
    v[1] = sym(w, d->name);
    v[2] = atom(w, kind_name(d->kind));
    return sexp_make_list(w->a, v, 3);
}

static const char *unit_path(const Sema *s, const HirUnit *u) {
    const char *p;

    /* the recorded location must be deterministic: prefer the display path
       (relative to the working directory) over the command-line spelling */
    if (u->mod && u->mod->rel)
        return u->mod->rel;
    if (u->mod && u->mod->path)
        return u->mod->path;
    p = srcmap_path(s->map, u->file);
    return p ? p : "";
}

static void source_hash(const Sema *s, const HirUnit *u, char out[65]) {
    size_t len = 0;
    const char *t = srcmap_text(s->map, u->file, &len);

    if (!t) {
        fs_sha256_hex("", 0, out);
        return;
    }
    fs_sha256_hex(t, len, out);
}

static SexpNode *unit_rec(W *w, const HirUnit *u) {
    Sn b;
    char hex[65];

    source_hash(w->s, u, hex);
    sn_init(&b, w->a);
    sn_push(&b, atom(w, "unit"));
    sn_push(&b, str(w, unit_path(w->s, u)));
    sn_push(&b, pair(w, "src", str(w, hex)));
    sn_push(&b, pair(w, "provided", bool_atom(w, u->provided)));
    sn_push(&b, pair(w, "dynamic", bool_atom(w, u->dynamic)));
    return sn_done(&b);
}

static SexpNode *config_rec(W *w, const HirUnit *u) {
    Sn b;
    char hex[65];
    const TargetCfg *t = w->s->opts.tcfg;
    CfgKV kv[3];
    Sb cc, fp;
    uint32_t n = 0, i;

    if (t) {
        n = sci_config_extras(w->s, u->fp_mode, kv, &cc, &fp);
        iface_config_hash(t, kv, n, hex);
    } else {
        fs_sha256_hex("", 0, hex);
    }
    sn_init(&b, w->a);
    sn_push(&b, atom(w, "config"));
    sn_push(&b, pair(w, "hash", str(w, hex)));
    for (i = 0; i < n; i++)
        sn_push(&b, sexp_make_list(w->a,
                (SexpNode *[3]){ atom(w, "kv"), str(w, kv[i].k), str(w, kv[i].v) }, 3));
    sn_push(&b, pair(w, "target", str(w, (t && t->name && *t->name) ? t->name : "host")));
    sn_push(&b, pair(w, "test", bool_atom(w, w->s->opts.test_mode)));
    sn_push(&b, pair(w, "dynamic", bool_atom(w, u->dynamic)));
    if (t) {
        sb_free(&cc);
        sb_free(&fp);
    }
    return sn_done(&b);
}

/* The hash of the interface an import was compiled against. The file exists:
 * `ensure_current` built it before this unit was processed. */
static void import_sci_hash(W *w, const Module *m, char out[65]) {
    char *p = iface_path_for(w->s, m);
    size_t n = 0;
    char *buf;

    out[0] = 0;
    if (!p)
        return;
    buf = fs_read_all(p, &n);
    if (buf) {
        sci_export_abi_hash(buf, n, out);
        free(buf);
    }
    free(p);
}

/* Was the import of `ir` written `include("x")` or `include(x)`? The two
 * forms search differently — a quoted path looks in the unit's own directory
 * first, a bare one starts at the `-I` roots — so `includes_stale` needs to
 * know which was used, and a record that omits the form made it re-check a
 * bare import as if it had been quoted (a file in the unit directory then
 * looked like a different resolution: a false SW_INCLUDE). The import record
 * keeps no form, but `u->imports` is built in source order by
 * `resolve_import`, so a cursor walks the file's own import nodes in the same
 * order. A name that does not match (a computed path, a deduplicated
 * repeat) leaves the cursor alone and falls back to `quoted`. */
static bool import_quoted(const HirUnit *u, const ImportRec *ir, uint32_t *cursor,
                          Sym *spelled) {
    const Node *file = u ? u->ast : NULL;

    (void)ir;
    if (spelled)
        *spelled = 0;
    while (file && cursor && *cursor < file->list.n) {
        const Node *n = file->list.v[(*cursor)++];

        if (!n || n->kind != NK_IMPORT || n->aux == IMP_CINCLUDE || !n->a)
            continue;
        if (spelled)
            *spelled = n->a->name;
        return n->a->kind != NK_BARE_PATH;
    }
    return true;
}

/* The written name and the resolved `rel` are the same text only when the
   root is `file`; through `std` or an `-I` root the written name is what the
   re-check must use, because `rel` is relative to a root that a later run may
   construct differently. Trust the written name only when it names this
   module (identical, or the same last component), so that a deduplicated or
   computed import never rewrites another module's spelling. */
static const char *import_written(const W *w, const Module *m, Sym spelled) {
    const char *s, *rel, *slash;

    rel = m && m->rel ? m->rel : (m && m->path ? m->path : "");
    if (!spelled)
        return rel;
    s = intern_str(w->s->in, spelled, NULL);
    if (!s || !*s)
        return rel;
    if (strcmp(rel, s) == 0)
        return rel;
    slash = strrchr(rel, '/');
    if (slash && strcmp(slash + 1, s) == 0)
        return s;
    return rel;
}

static SexpNode *import_rec(W *w, const ImportRec *ir, const HirUnit *u, uint32_t *cursor) {
    Sn b;
    const Module *m = ir->mod;
    SexpNode *found;
    char hex[65];
    Sym spelled = 0;
    bool quoted = import_quoted(u, ir, cursor, &spelled);

    import_sci_hash(w, m, hex);
    sn_init(&b, w->a);
    sn_push(&b, atom(w, "import"));
    /* The first atom is the *name as written*, because `includes_stale`
       re-resolves it: a rel path is relative to whatever the root was when it
       was written and may not resolve again. The resolved root and rel stay
       in `found` for display and for `--sci-dir`. */
    sn_push(&b, str(w, import_written(w, m, spelled)));
    sn_push(&b, atom(w, quoted ? "quoted" : "bare"));
    if (ir->alias)
        sn_push(&b, pair(w, "alias", sym(w, ir->alias)));
    else
        sn_push(&b, pair(w, "alias", atom(w, "none")));
    {
        SexpNode *fv[2];

        fv[0] = pair(w, "root", atom(w, m && m->root ? m->root : "file"));
        fv[1] = pair(w, "rel", str(w, m && m->rel ? m->rel : ""));
        found = sexp_make_list(w->a, (SexpNode *[3]){ atom(w, "found"), fv[0], fv[1] }, 3);
    }
    sn_push(&b, found);
    sn_push(&b, pair(w, "sci", str(w, hex)));
    {
        char *ip = m ? iface_path_for(w->s, m) : NULL;
        const char *shown = ip;

        /* record a deterministic location: relative to the working directory
           when the interface sits below it */
        if (ip) {
            char *cwd = getcwd(NULL, 0);
            size_t n = cwd ? strlen(cwd) : 0;

            if (cwd && ip[0] == '/' && strncmp(ip, cwd, n) == 0 && ip[n] == '/')
                shown = ip + n + 1;
            free(cwd);
        }
        if (shown && *shown)
            sn_push(&b, pair(w, "path", str(w, shown)));
        free(ip);
    }
    return sn_done(&b);
}

/* An embedded file (Q155/Q156). The bytes are never stored: `rel`, `len` and
   `sha` are what a later pass re-reads and verifies.

   `root` is the *index* of the search root, which is exactly what
   `EmbedRec.root_kind` means and what `stale.c:embed_root` uses: 0 is the
   unit's directory, 1..nincdirs are the `-I` directories in order, then the
   `--embed-allow` entries. Every index above 0 used to be written as the
   word `include` and read back as 1, so an embed found through the second
   `-I` (or through `--embed-allow`) was re-read from the first one and the
   unit looked permanently stale (SW_EMBED, E404 under --no-rebuild). The
   number keeps the record reversible; 0 stays spelled `file`. */
static SexpNode *embed_rec(W *w, const EmbedRec *e) {
    Sn b;
    char kb[16];

    sn_init(&b, w->a);
    sn_push(&b, atom(w, "embed"));
    sn_push(&b, str(w, e->rel ? e->rel : ""));
    if (e->root_kind == 0) {
        sn_push(&b, pair(w, "root", atom(w, "file")));
    } else {
        snprintf(kb, sizeof kb, "%d", e->root_kind);
        sn_push(&b, pair(w, "root", atom(w, kb)));
    }
    {
        char nb[32];

        snprintf(nb, sizeof nb, "%llu", (unsigned long long)e->len);
        sn_push(&b, pair(w, "len", atom(w, nb)));
    }
    sn_push(&b, pair(w, "sha", str(w, e->sha)));
    return sn_done(&b);
}

/* A C header brought in by `cinclude` (Q65). Source order matters on the
   emission side, so the records are written in `u->cincs` order. The
   record holds roots and relative paths only — never the header bytes and
   never an absolute path (Requirement 10) — plus the header's SHA-256, the
   SHA-256 of the predefined-macro state it depends on, and the C compiler
   identity the translation ran under (Requirement 33, Q158). */
static SexpNode *cinc_rec(W *w, const CincRec *r) {
    Sn b;
    SexpNode *fv[2], *found;
    const char *root;
    const char *rel = r->rel ? r->rel : "";

    switch (r->root_kind) {
    case 0: root = "file"; break;
    case 1: root = "include"; break;
    case 2: root = "std"; break;
    case -1: root = "cc"; break;       /* resolved by the C compiler only */
    default: root = "include"; break;
    }
    if (rel[0] == '/') {
        const char *slash = strrchr(rel, '/');

        rel = slash ? slash + 1 : rel;   /* never an absolute path */
    }
    fv[0] = pair(w, "root", atom(w, root));
    fv[1] = pair(w, "rel", str(w, rel));
    found = sexp_make_list(w->a, (SexpNode *[3]){ atom(w, "found"), fv[0], fv[1] }, 3);
    sn_init(&b, w->a);
    sn_push(&b, atom(w, "cinclude"));
    sn_push(&b, str(w, r->name ? r->name : ""));
    sn_push(&b, atom(w, r->quoted ? "quoted" : "bare"));
    sn_push(&b, found);
    sn_push(&b, pair(w, "sha", str(w, r->sha)));
    sn_push(&b, pair(w, "macros", str(w, r->macros)));
    sn_push(&b, pair(w, "cc", str(w, r->cc ? r->cc : "")));
    return sn_done(&b);
}

static SexpNode *section(W *w, const char *name, const Sn *recs) {
    Sn b;
    char hdr[64];

    snprintf(hdr, sizeof hdr, "@%s", name);
    sn_init(&b, w->a);
    sn_push(&b, atom(w, hdr));
    for (size_t i = 0; i < recs->n; i++)
        sn_push(&b, recs->v[i]);
    return sn_done(&b);
}

/* @decls carries the plain declaration records and, after them, the compile-
   time records that sci_write_ct.c builds (ctfn bodies, private constants,
   hidden exports). sci_write_ct_records writes unindented lines, so they are
   captured and indented here to match the section layout. */
static int write_decls(Sb *out, W *w, const HirUnit *u, Sn *decls) {
    Sb ct;
    size_t i, k;

    sb_init(&ct);
    if (sci_write_ct_records(&w->cx, u, &ct) != 0) {
        sb_free(&ct);
        return 1;
    }
    sb_puts(out, "(@" SCI_SECTION_DECLS "\n");
    for (i = 0; i < decls->n; i++) {
        sb_puts(out, "  ");
        sexp_write_canonical(out, decls->v[i]);
        sb_putc(out, '\n');
    }
    for (k = 0; k < sb_len(&ct);) {
        size_t start = k;

        while (k < sb_len(&ct) && sb_str(&ct)[k] != '\n')
            k++;
        if (k > start) {
            sb_puts(out, "  ");
            sb_putn(out, sb_str(&ct) + start, k - start);
            sb_putc(out, '\n');
        }
        k++;
    }
    sb_puts(out, ")\n");
    sb_free(&ct);
    return 0;
}

static int write_section(Sb *out, SexpNode *sec) {
    if (!sec)
        return 1;
    sexp_write(out, sec);
    sb_putc(out, '\n');
    return 0;
}

int sci_write(Sema *s, const HirUnit *u, FILE *out) {
    Arena *a;
    Sb b;
    W w;
    Sn unit, cfg, imports, decls;
    int rc = 0;

    if (!s || !u || !out)
        return 1;
    a = arena_new();
    w.s = s;
    w.a = a;
    w.cx.s = s;
    w.cx.a = a;
    w.cx.mod = u->mod;
    w.cx.params = NULL;
    w.cx.d = NULL;
    w.cx.file = u->file;

    sb_init(&b);
    sb_printf(&b, "%s\n", SCI_VERSION_LINE);
    sb_printf(&b, "(build \"%s\")\n", sc_compiler_build_id);

    sn_init(&unit, a);
    sn_push(&unit, unit_rec(&w, u));
    rc |= write_section(&b, section(&w, SCI_SECTION_UNIT, &unit));

    sn_init(&cfg, a);
    sn_push(&cfg, config_rec(&w, u));
    rc |= write_section(&b, section(&w, SCI_SECTION_CONFIG, &cfg));

    sn_init(&imports, a);
    {
        /* One cursor over the file's import nodes, in the same source order
           `u->imports` was built in (see import_quoted). */
        uint32_t cursor = 0;

        for (uint32_t i = 0; i < u->nimports; i++) {
            ImportRec *ir = &u->imports[i];

            if (!ir->cinc && ir->mod)
                sn_push(&imports, import_rec(&w, ir, u, &cursor));
        }
    }
    rc |= write_section(&b, section(&w, SCI_SECTION_IMPORTS, &imports));

    sn_init(&decls, a);
    for (uint32_t i = 0; i < u->hidden.n; i++)
        if (u->hidden.v[i])
            sn_push(&decls, hidden_rec(&w, u->hidden.v[i]));
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *d = u->items.v[i];
        SexpNode *r;

        if (!d)
            continue;
        if (!(d->flags & DF_PUB) && d->kind != DK_LAW && d->kind != DK_SATISFY)
            continue;
        r = decl_rec(&w, d);
        if (r)
            sn_push(&decls, r);
    }
    rc |= write_decls(&b, &w, u, &decls);

    /* @embeds and @cincs record what the unit depends on outside the source
       tree (Q155, Q65). Both are read by the staleness rules (SW_EMBED,
       SW_CINC) and were previously read-only, so an interface never carried
       them and an importer could not check them. */
    if (u->nembeds) {
        Sn emb;

        sn_init(&emb, a);
        for (uint32_t i = 0; i < u->nembeds; i++)
            sn_push(&emb, embed_rec(&w, &u->embeds[i]));
        rc |= write_section(&b, section(&w, SCI_SECTION_EMBEDS, &emb));
    }
    if (u->ncincs) {
        Sn cin;

        sn_init(&cin, a);
        for (uint32_t i = 0; i < u->ncincs; i++)
            sn_push(&cin, cinc_rec(&w, &u->cincs[i]));
        rc |= write_section(&b, section(&w, SCI_SECTION_CINCS, &cin));
    }

    /* sections owned by other stages: each registered kind appends its
       own framed section (decision contract in docs/interface-format.md) */
    for (size_t ki = 0; ki < iface_kind_count(); ki++) {
        const IfaceKind *k = iface_kind_at(ki);
        Sb t;

        if (!k || !k->write)
            continue;
        sb_init(&t);
        if (k->write(s, u, &t) != 0) {
            sb_free(&t);
            rc = 1;
            break;
        }
        if (sb_len(&t)) {
            sb_putn(&b, sb_str(&t), sb_len(&t));
            if (sb_str(&t)[sb_len(&t) - 1] != '\n')
                sb_putc(&b, '\n');
        }
        sb_free(&t);
    }

    if (rc == 0 && sb_len(&b) &&
        fwrite(sb_str(&b), 1, sb_len(&b), out) != sb_len(&b))
        rc = 1;

    sb_free(&b);
    arena_free(a);
    return rc;
}

/* Whole-document rewrite (sema item 3b). `sci_write` produces an interface for
   a unit; this takes the previously read document as well and re-emits any
   section this compiler does not own *verbatim* from its recorded raw text, so
   rewriting an interface never drops what a other stages wrote into it
   (Requirement 13). Sections the writer does own are regenerated, never
   copied. */
static bool writer_owns(const char *name) {
    static const char *owned[] = {
        SCI_SECTION_UNIT, SCI_SECTION_CONFIG, SCI_SECTION_IMPORTS,
        SCI_SECTION_DECLS, SCI_SECTION_EMBEDS, SCI_SECTION_CINCS,
    };

    if (!name)
        return true;
    for (size_t i = 0; i < sizeof owned / sizeof owned[0]; i++)
        if (strcmp(name, owned[i]) == 0)
            return true;
    for (size_t ki = 0; ki < iface_kind_count(); ki++) {
        const IfaceKind *k = iface_kind_at(ki);

        if (k && k->name && strcmp(name, k->name) == 0)
            return true;
    }
    return false;
}

int sci_write_doc(Sema *s, const HirUnit *u, const Sci *prev, FILE *out) {
    int rc;

    if (!s || !u || !out)
        return 1;
    rc = sci_write(s, u, out);          /* owned sections, unchanged */
    if (rc == 0 && prev && prev->doc) {
        /* Append the foreign sections after the owned ones. Their raw text is
           exact, including the framing, so this is a copy and not a reprint. */
        for (size_t i = 0; i < sexp_section_count(prev->doc); i++) {
            const SexpSection *sec = sexp_section_at(prev->doc, i);

            if (!sec || !sec->raw || writer_owns(sec->name))
                continue;
            if (fwrite(sec->raw, 1, sec->rawlen, out) != sec->rawlen) {
                rc = 1;
                break;
            }
            if (sec->rawlen && sec->raw[sec->rawlen - 1] != '\n' && fputc('\n', out) == EOF) {
                rc = 1;
                break;
            }
        }
    }
    return rc;
}
