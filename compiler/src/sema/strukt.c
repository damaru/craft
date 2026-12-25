#include "sema/tc.h"
#include "sema/tc_chain.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/scope.h"
#include "sema/sema.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "ct/hyg_stamp.h"
#include "ct/ct.h"

/* struct literals and field access. A struct literal's head names a
   struct, union or alias of one; each written field is checked against the
   declared field type and an omitted field must be Zeroable (E301). Outside
   the declaring unit every field of a literal or accessed field must be `pub`
   (E204). Field access looks through borrows and owners, needs `unsafe` for a
   raw pointer, and defers to a HasField obligation while the base type is an
   inference variable. the dynamic/test stage's DynHooks.field and the generics stage's parameter routing win
   over the static lookup. */

/* #1: a struct literal of a generic type. The head of `Box { v: 3 }`
   names the declaration, whose declared type is `Box(T)`; comparing that
   against the expected `Box(i32)` by coercion turned every generic literal
   into E300, and a bare head in an unchecked position never got a concrete
   type at all. The literal's head is now instantiated: explicit type or
   constant arguments written as `Box(i32) {... }` are used when present,
   and otherwise each parameter becomes a fresh inference variable, so the
   literal's type unifies with the expected type and the fields are checked
   against the instantiation's field types (as enum_ty does for variants). */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *ty_err_of(Tc *tc) {
    return tc->tctx ? ty_err(tc->tctx) : NULL;
}

static const Type *set_err(Tc *tc, HirExpr *e, const Type *t) {
    e->ty = t ? t : ty_err_of(tc);
    return e->ty;
}

static bool is_agg(const Type *t) {
    return t && t->kind == TY_ADT && t->decl;
}

static HirDef *field_at(const Type *adt, uint32_t i) {
    const HirDef *d = adt ? adt->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION) ||
        i >= d->as.agg.fields.n)
        return NULL;
    return d->as.agg.fields.v[i];
}

static uint32_t field_count(const Type *adt) {
    const HirDef *d = adt ? adt->decl : NULL;

    if (!d || (d->kind != DK_STRUCT && d->kind != DK_UNION))
        return 0;
    return d->as.agg.fields.n;
}

static bool field_lookup(const Type *adt, Sym name, uint32_t *out) {
    uint32_t n = field_count(adt);

    for (uint32_t i = 0; i < n; i++)
        if (field_at(adt, i)->name == name) {
            if (out)
                *out = i;
            return true;
        }
    return false;
}

static const Type *field_ty(Tc *tc, const Type *adt, uint32_t i) {
    const TyHost *h = tyctx_host(tc->tctx);
    const Type *t = h && h->field ? h->field(h->self, adt, i) : NULL;
    HirDef *f;

    if (t)
        return t;
    f = field_at(adt, i);
    return f ? f->ty : NULL;
}

/* Fields are private to the defining unit by default (§4.3a). A field
 * access written inside a `quote` is the defining unit's own code (Q152): the
 * expansion carries the quote's hygiene stamp, and the stamp names the unit
 * the quote was written in, so a macro of `std/str` may build its own private
 * fields wherever it is expanded. AT is the AST node of the access, NULL for
 * a check with no written position (then the caller's unit decides). */
static bool field_visible(Tc *tc, const HirDef *f, const Node *at) {
    HirUnit *site;

    if (!f)
        return false;
    if ((f->flags & DF_PUB) || hir_unit_same(f->unit, tc->unit))
        return true;
    site = hyg_defsite_unit(tc->sema, at);
    return site != NULL && hir_unit_same(site, f->unit);
}

static void report_private(Tc *tc, Pos at, Sym name) {
    tc_err(tc, at, E_204, "'%s' is private to its unit",
           tyctx_sym_str(tc->tctx, name));
}

static void report_no_field(Tc *tc, Pos at, Sym name, const Type *base) {
    char ts[192];

    ty_str_buf(tc->tctx, ty_prune(base), ts, sizeof ts);
    tc_err(tc, at, E_200, "type '%s' has no field '%s'", ts,
           tyctx_sym_str(tc->tctx, name));
}

/* A field access where a method of the same name exists: `v.len` on a
   `Vec(T)` or `String` names the method to call instead of only reporting
   E200 (field-before-method Q128 still applies when a field exists). */
static void report_no_field_access(Tc *tc, Pos at, Sym name,
                                   const Type *base) {
    const Type *t = ty_prune(base);

    if (method_lookup(tc, t, name, at)) {
        char ts[192];

        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        tc_err(tc, at, E_200, "type '%s' has no field '%s'; use .%s()",
               ts, tyctx_sym_str(tc->tctx, name),
               tyctx_sym_str(tc->tctx, name));
        return;
    }
    report_no_field(tc, at, name, base);
}

/* (language.md §7.2, AC-11.z): a raw pointer does not auto-dereference
   for field access. The diagnostic names the explicit form rather than
   reporting a missing field on the pointer type. */
static void report_ptr_field(Tc *tc, Pos at, Sym name, const Type *ptr) {
    char ts[192];

    ty_str_buf(tc->tctx, ty_prune(ptr), ts, sizeof ts);
    tc_err(tc, at, E_200,
           "cannot access field `%s` through raw pointer `%s`; "
           "dereference explicitly with `(*p).%s`",
           tyctx_sym_str(tc->tctx, name), ts, tyctx_sym_str(tc->tctx, name));
}

/* Peel the borrow and owner wrappers that field access looks through. A raw
   pointer is not peeled: `p.f` on `p: ptr(T)` is E200 naming
   `(*p).f`. */
static const Type *peel(const Type *t) {
    for (;;) {
        t = ty_prune(t);
        if (!t)
            return NULL;
        switch (t->kind) {
        case TY_REF:
        case TY_MUT:
        case TY_OWN:
        case TY_GC:
            t = t->elem;
            continue;
        default:
            return t;
        }
    }
}

/* The declaration a literal head names. parser writes a plain head as a name and
   an applied one as a call `Box(i32)`, whose callee is the head and whose
   arguments are the explicit type/constant arguments. */
static HirDef *head_decl(const HirExpr *head) {
    const HirExpr *h = head;

    if (h && h->kind == HX_CALL)
        h = h->a;
    if (!h || (h->kind != HX_DEF && h->kind != HX_QUAL))
        return NULL;
    return (HirDef *)genh_canon_def(h->def);
}

/* The declared type of a struct literal's head expression. */
static const Type *lit_head(Tc *tc, HirDef *d) {
    if (!d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT: return tc_item_struct(tc, d);
    case DK_UNION:  return tc_item_union(tc, d);
    case DK_ALIAS:  return tc_item_alias(tc, d);
    default:        return NULL;
    }
}

/* A declaration that names a type rather than a value (a literal head's
   explicit argument, or its callee). */
static bool type_def_kind(DefKind k) {
    switch (k) {
    case DK_PRIM: case DK_CTOR: case DK_STRUCT: case DK_ENUM: case DK_UNION:
    case DK_ALIAS: case DK_FOREIGN_TYPE: case DK_TPARAM: case DK_CPARAM:
    case DK_LPARAM:
        return true;
    default:
        return false;
    }
}

/* One explicit type argument of a head: either an elaborated HX_TYPE or a
   name that resolves to a type declaration. */
static const Type *head_type_arg(Tc *tc, HirExpr *a) {
    HirTy *ht;

    if (!a)
        return NULL;
    if (a->kind == HX_TYPE)
        return a->tyarg ? ty_elab(tc, a->tyarg, TYOF_LOCAL) : NULL;
    if ((a->kind == HX_DEF || a->kind == HX_QUAL) && a->def &&
        type_def_kind(a->def->kind)) {
        ht = hty_new(tc->sema, HT_NAME, a->pos);
        if (!ht)
            return NULL;
        ht->def = a->def;
        return ty_elab(tc, ht, TYOF_LOCAL);
    }
    return NULL;
}

/* The generics of a literal head's declaration (aggregates only: a generic
   alias keeps its own elaboration path in alias.c). */
static const HirGenerics *decl_generics(const HirDef *d) {
    if (!d)
        return NULL;
    switch (d->kind) {
    case DK_STRUCT:
    case DK_UNION: return &d->as.agg.gen;
    default:       return NULL;
    }
}

/* Type every node of a `Box(i32)` head so the verifier never walks an
   untyped expression: the call, its callee name and any argument whose type
   the explicit-argument pass did not set. */
static void type_call_head(Tc *tc, HirExpr *head, const Type *adt) {
    if (!head || head->kind != HX_CALL)
        return;
    head->ty = adt;
    if (head->a && !head->a->ty)
        head->a->ty = adt;
    for (uint32_t i = 0; i < head->list.n; i++)
        if (head->list.v[i] && !head->list.v[i]->ty)
            head->list.v[i]->ty = ty_err_of(tc);
}

/* The instantiated type of a generic struct/union literal. Explicit head
   arguments are taken positionally (one per parameter, by kind); an omitted
   parameter is a fresh inference variable (or an elided region / neutral
   constant term). The result is unified with the expected type, so
   `const b: Box(i32) = Box { v: 3 }` types the literal as `Box(i32)` and
   checks `v` against `i32` (#1). */
static const Type *agg_inst_ty(Tc *tc, const HirDef *d, const HirGenerics *gen,
                               HirExpr *head, Pos at, const Expect *ex) {
    const Type *want = (ex && ex->ty) ? ty_prune(ex->ty) : NULL;
    const Type **ts = NULL;
    const Region **rs = NULL;
    const ConstTerm **cs = NULL;
    uint32_t nt = 0, nr = 0, nc = 0, i, na = 0;
    bool explicit_head = head && head->kind == HX_CALL;
    const char *name = tyctx_sym_str(tc->tctx, d->name);
    const Type *inst;

    if (want && has_err(want))
        return want;
    if (explicit_head)
        na = head->list.n;
    /* The expected type already names the declaration and the head wrote no
       arguments of its own: take it as it is. Creating fresh variables here
       would register them with inference and leave them unbound. */
    if (!na && want && want->kind == TY_ADT && want->decl == (const void *)d)
        return want;
    if (na && gen && na > gen->params.n) {
        tc_err(tc, at, E_300, "`%s` takes %u type and constant argument%s, got %u",
               name, (unsigned)gen->params.n, gen->params.n == 1 ? "" : "s",
               (unsigned)na);
        return ty_err_of(tc);
    }
    if (na && gen && na < gen->params.n) {
        uint32_t need = 0;

        for (i = 0; i < gen->params.n; i++)
            if (gen->params.v[i] && gen->params.v[i]->kind != DK_LPARAM)
                need++;
        if (na < need) {
            tc_err(tc, at, E_309,
                   "`%s` takes %u type and constant argument%s; give all of them or none "
                   "(got %u)", name, (unsigned)need, need == 1 ? "" : "s", (unsigned)na);
            return ty_err_of(tc);
        }
    }
    if (gen && gen->params.n) {
        ts = arena_alloc(tyctx_arena(tc->tctx), gen->params.n * sizeof *ts);
        rs = arena_alloc(tyctx_arena(tc->tctx), gen->params.n * sizeof *rs);
        cs = arena_alloc(tyctx_arena(tc->tctx), gen->params.n * sizeof *cs);
        for (i = 0; i < gen->params.n; i++) {
            const HirDef *p = gen->params.v[i];
            HirExpr *a = (explicit_head && i < head->list.n) ? head->list.v[i] : NULL;
            DefKind k = p ? p->kind : DK_TPARAM;

            if (k == DK_CPARAM) {
                const ConstTerm *ct;
                const Type *want = NULL;

                if (!a || (p && (p->flags & DF_GHOST))) {
                    if (a) {
                        bool prev_g = tc->in_ghost;
                        tc->in_ghost = true;
                        (void)check_expr(tc, a, NULL);
                        tc->in_ghost = prev_g;
                    }
                    cs[nc++] = cterm_val(tc->tctx, 0);
                    continue;
                }
                if (p && p->as.local.ty)
                    want = ty_elab(tc, p->as.local.ty, TYOF_LOCAL);
                if (want && has_err(want))
                    want = NULL;
                ct = tc_const_term(tc, a, want);
                if (!ct) {
                    a->ty = ty_err_of(tc);
                    tc_err(tc, a->pos, E_308, "argument %u of `%s` must be a constant",
                           (unsigned)(i + 1), name);
                    return ty_err_of(tc);
                }
                cs[nc++] = ct;
            } else if (k == DK_LPARAM) {
                rs[nr++] = region_elided(tc->tctx);
            } else if (a) {
                const Type *t = head_type_arg(tc, a);

                if (!t) {
                    a->ty = ty_err_of(tc);
                    tc_err(tc, a->pos, E_308, "argument %u of `%s` must be a type",
                           (unsigned)(nt + 1), name);
                    return ty_err_of(tc);
                }
                a->ty = t;
                ts[nt++] = t;
            } else {
                ts[nt++] = tc->infer
                    ? infer_fresh(tc->infer, VK_GENERAL, at, false)
                    : ty_var(tc->tctx, VK_GENERAL, at, false);
            }
        }
    }
    inst = ty_adt(tc->tctx, d, ts, nt, rs, nr, cs, nc);
    /* A head with no arguments of its own takes the expected type as the
       instantiation (its field types are already the instantiated ones);
       otherwise the built instantiation is unified with the expectation so
       inference sees the same instantiation, and with no Infer (a constant
       context or a unit fixture) the shapes must already agree. */
    if (!na && want && want->kind == TY_ADT && want->decl == (const void *)d)
        return want;
    if (want && tc->infer) {
        if (tc_unify(tc, inst, want, (InferOrigin){ at, "struct literal" }))
            return ty_prune(want);
        return ty_err_of(tc);
    }
    if (want && !tc->infer && want->shape != inst->shape) {
        char have[192], need[192];

        ty_str_buf(tc->tctx, inst, have, sizeof have);
        ty_str_buf(tc->tctx, want, need, sizeof need);
        return tc_err(tc, at, E_300,
                      "struct literal yields '%s', expected '%s'", have, need);
    }
    return inst;
}

/* The head's nodes need types even when the head is a `Box(i32)` call. */
static void type_head_exprs(Tc *tc, HirExpr *head, const Type *adt) {
    if (!head)
        return;
    if (head->kind != HX_CALL) {
        if (!head->ty)
            head->ty = adt;
        return;
    }
    type_call_head(tc, head, adt);
}

/* A rejected struct literal must still leave its field values typed: the
   verifier walks every reachable expression and aborts on an untyped one, so
   leaving them would turn a reportable error into a compiler abort. */
static void check_values(Tc *tc, HirExpr *e) {
    for (uint32_t i = 0; i < e->list.n; i++)
        if (e->list.v[i])
            (void)check_expr(tc, e->list.v[i], NULL);
}

/* ---- deferred HasField obligation ---- */

static ObResult field_ob(Infer *in, Oblig *o, void *user) {
    Tc *tc = user;
    (void)in;   /* tc->infer is this same Infer; tc_unify needs the Tc for the chain */
    HirExpr *e = o->node;
    const Type *base;
    uint32_t idx;


    base = ty_prune(o->a);
    if (!base || base->kind == TY_VAR)
        return OBR_STUCK;
    if (base->kind == TY_ERR || has_err(base)) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_SOLVED;
    }

    base = peel(base);
    if (!base || base->kind == TY_VAR)
        return OBR_STUCK;
    if (base->kind == TY_ERR || has_err(base)) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_SOLVED;
    }
    if (base->kind == TY_PARAM)
        return OBR_STUCK;   /* an inferred parameter cannot name a field (E311) */
    if (base->kind == TY_PTR) {
        /* a raw pointer does not auto-dereference for a field. */
        if (e) {
            report_ptr_field(tc, o->at, o->name, base);
            e->ty = ty_err_of(tc);
        }
        return OBR_FAILED;
    }
    if (!is_agg(base) || !field_lookup(base, o->name, &idx)) {
        if (e)
            report_no_field_access(tc, o->at, o->name, base);
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!field_visible(tc, field_at(base, idx), e ? e->ast : NULL)) {
        if (e)
            report_private(tc, o->at, o->name);
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!tc_unify(tc, o->b, field_ty(tc, base, idx),
                  (InferOrigin){ o->at, "field access" })) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (!tc_unify(tc, o->b, field_ty(tc, base, idx),
                  (InferOrigin){ o->at, "field access" })) {
        if (e)
            e->ty = ty_err_of(tc);
        return OBR_FAILED;
    }
    if (e)
        e->ty = ty_prune(o->b);
    return OBR_SOLVED;
}

static const Type *defer_field(Tc *tc, HirExpr *e, const Type *base) {
    const Type *want;
    Oblig o;

    if (!tc->infer) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_311,
                      "cannot resolve field access; add a type annotation");
    }
    want = infer_fresh(tc->infer, VK_GENERAL, e->pos, false);
    memset(&o, 0, sizeof o);
    o.k = OB_HAS_FIELD;
    o.at = e->pos;
    o.a = base;
    o.b = want;
    o.name = e->name;
    o.node = e;
    o.in_unsafe = tc->in_unsafe;   /* Q58: the context of the tokens, not of the solver */
    infer_set_handler(tc->infer, OB_HAS_FIELD, field_ob, tc);
    infer_defer(tc->infer, &o);
    return e->ty = want;
}

/* A tuple field `t.N`; owns tuple values, this is the shared access rule. */
static const Type *tuple_field(Tc *tc, HirExpr *e, const Type *base) {
    const Type *t = ty_prune(base);
    HirCore *c;

    if (e->op >= t->n) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_307,
                      "tuple field %u is out of range for a tuple of %u elements",
                      e->op, t->n);
    }
    /* Core elimination: the tuple-field sugar becomes HK_FIELD_TUPLE, so later
       stages never see NK order or a.0/.1 spelling. hir_core.h has no builder
       for this kind yet, so the node is built here directly. */
    c = arena_alloc(tyctx_arena(tc->tctx), sizeof *c);
    memset(c, 0, sizeof *c);
    c->kind = HK_FIELD_TUPLE;
    c->u.field.field = e->op;
    e->kind = HK_FIELD_TUPLE;
    e->ext = c;
    return e->ty = t->kids[e->op];
}

/* `.len` on an array, slice or str yields usize (Q164 family). */
static bool is_len_sym(Tc *tc, Sym s) {
    const char *p = tc->names ? intern_str(tc->names, s, NULL) : NULL;

    return p && strcmp(p, "len") == 0;
}

const Type *check_field(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *base, *t, *d;
    uint32_t idx;


    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_399, "field access without a base");
    }

    /* MD-1: a method referenced as a value through a type application or a
       type expression (`Map(K, V).has`, `str.from_bytes`). The head type
       supplies the method's head parameters; the result is the method's
       function type, like a bare `Type.name` value. */
    if (tc_is_type_expr(e->a)) {
        const Type *head = tc_elab_type_expr(tc, e->a);
        HirDef *m;

        if (!head || has_err(head))
            return set_err(tc, e, ty_err_of(tc));
        m = method_lookup(tc, head, e->name, e->pos);
        if (!m) {
            char ts[192];

            ty_str_buf(tc->tctx, ty_prune(head), ts, sizeof ts);
            e->ty = ty_err_of(tc);
            return tc_err(tc, e->pos, E_200, "type '%s' has no method '%s'",
                          ts, tyctx_sym_str(tc->tctx, e->name));
        }
        if (m->unit && m->unit != tc->unit && !(m->flags & DF_PUB)) {
            e->ty = ty_err_of(tc);
            return tc_err(tc, e->pos, E_204,
                          "method '%s' is private to its unit",
                          tyctx_sym_str(tc->tctx, e->name));
        }
        e->kind = HX_QUAL;
        e->def = m;
        if (tc->gen && tc->gen->type_app_value) {
            const Type *r = tc->gen->type_app_value(tc->gen->self, tc, e, head, ex);

            if (r)
                return r;
        }
        {
            const Type *sig = sema_sig_of(tc, m);

            if (!sig) {
                e->ty = ty_err_of(tc);
                return tc_err(tc, e->pos, E_399, "method '%s' has no signature",
                              tyctx_sym_str(tc->tctx, e->name));
            }
            return e->ty = sig;
        }
    }

    {
        const Expect *bexp = ex;
        Expect base_ex;

        /* Field access through an indexed place propagates the place context
           to the index: value/shared context selects `IndexRef`, exclusive
           context keeps `IndexMut`. Other bases keep their caller context so
           ordinary field reads retain the same use-mode tracking. */
        if (e->a->kind == HX_INDEX || e->a->kind == HK_INDEX_BI) {
            base_ex.ty = ex ? ex->ty : NULL;
            base_ex.cx = (ex && ex->cx == CX_EXCL) ? CX_EXCL : CX_SHARED;
            bexp = &base_ex;
        }
        base = check_expr(tc, e->a, bexp);
    }
    if (!base)
        return set_err(tc, e, ty_err_of(tc));
    if (has_err(base))
        return set_err(tc, e, ty_prune(base));

    if (tc->dyn && tc->dyn->field) {
        d = tc->dyn->field(tc->dyn->self, tc, e, base, e->name);
        if (d)
            return e->ty = d;
    }
    if (e->name && is_len_sym(tc, e->name)) {
        const Type *lt = ty_prune(base);

        if (lt && (lt->kind == TY_ARRAY || lt->kind == TY_SLICE ||
                   lt->kind == TY_SLICE_MUT || lt->kind == TY_STR))
            return e->ty = ty_prim(tc->tctx, P_USIZE);
    }


    d = tc_param_route(tc, e, PU_FIELD, base);
    if (d)
        return e->ty = d;

    t = ty_prune(base);
    if (t && t->kind == TY_TUPLE)
        return tuple_field(tc, e, t);
    if (t && t->kind == TY_VAR)
        return defer_field(tc, e, base);

    t = peel(t);
    if (!t)
        return set_err(tc, e, ty_err_of(tc));
    if (t->kind == TY_VAR)
        return defer_field(tc, e, t);
    if (t->kind == TY_PARAM) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_311,
                      "cannot resolve a field of an abstract type; add a type annotation");
    }
    if (t->kind == TY_ERR || has_err(t))
        return set_err(tc, e, ty_err_of(tc));
    if (t->kind == TY_PTR) {
        /* (language.md §7.2, AC-11.z): a raw pointer does not
           auto-dereference for field access; the message names `(*p).f`. */
        report_ptr_field(tc, e->pos, e->name, t);
        return set_err(tc, e, ty_err_of(tc));
    }

    if (!is_agg(t) || !field_lookup(t, e->name, &idx)) {
        /* `.len` as a field-style shortcut for a `len()` method on an
           aggregate (Args, Vec, String): synthesize and check the method
           call so the lowering is the ordinary method call. */
        if (is_len_sym(tc, e->name) &&
            method_lookup(tc, t, e->name, e->pos)) {
            HirExpr *callee = hexpr_new(tc->sema, HX_MEMBER, e->pos);
            HirExpr *call = hexpr_new(tc->sema, HX_CALL, e->pos);
            const Type *r;

            callee->a = e->a;
            callee->name = e->name;
            callee->pos = e->pos;
            callee->ast = e->ast;
            callee->hyg = e->hyg;
            call->a = callee;
            call->pos = e->pos;
            call->ast = e->ast;
            call->hyg = e->hyg;
            r = check_method_call(tc, call, ex);
            if (r) {
                *e = *call;
                return e->ty = r;
            }
        }
        report_no_field_access(tc, e->pos, e->name, t);
        return set_err(tc, e, ty_err_of(tc));
    }
    if (!field_visible(tc, field_at(t, idx), e->ast)) {
        report_private(tc, e->pos, e->name);
        return set_err(tc, e, ty_err_of(tc));
    }
    if ((field_at(t, idx)->flags & DF_GHOST) && !tc->in_ghost && !tc->no_effect) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_500,
                      "ghost field '%s' cannot be accessed in a runtime expression",
                      tyctx_sym_str(tc->tctx, e->name));
    }
    {
        const Type *ft = field_ty(tc, t, idx);

        /* Returning NULL here left the node untyped, and `check_expr` then
           reported the construct itself as unimplemented ("expression kind
           10"): that is how stayed hidden. A field whose type was
           never elaborated must say so. */
        if (!ft) {
            char ts[192];

            ty_str_buf(tc->tctx, ty_prune(t), ts, sizeof ts);
            e->ty = ty_err_of(tc);
            return tc_err(tc, e->pos, E_399, "field '%s' of '%s' has no type",
                          tyctx_sym_str(tc->tctx, e->name), ts);
        }
        return e->ty = ft;
    }
}

/* ---- struct literals ---- */

static HirStmt *mk_struct_let(Tc *tc, HirDef *d, HirExpr *init, Pos at) {
    HirPat *pat = arena_alloc(tc->sema->arena, sizeof *pat);
    HirStmt *st = arena_alloc(tc->sema->arena, sizeof *st);

    memset(pat, 0, sizeof *pat);
    pat->kind = HP_BIND;
    pat->pos = at;
    pat->ty = d->ty;
    pat->def = d;

    memset(st, 0, sizeof *st);
    st->kind = HS_LET;
    st->pos = at;
    st->pat = pat;
    st->def = d;
    st->init = init;
    return st;
}

static HirExpr *mk_struct_local_read(Tc *tc, HirDef *d, Pos at) {
    HirExpr *rd = hir_mk_local_fresh(tc->sema, at, d, d->ty);
    const Type *t = ty_prune(d->ty);

    rd->flags2 = (t && ty_is_copy(tc->tctx, t)) ? F2_USE_COPY : F2_USE_MOVE;
    return rd;
}

const Type *check_structlit(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *adt, *ft;
    const HirDef *decl;
    HirDef *hd;
    const HirGenerics *gen;
    uint32_t n;
    char ts[192];

    if (!tc || !e)
        return NULL;
    if (!e->a) {
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_399, "struct literal without a type");
    }

    hd = head_decl(e->a);
    adt = hd ? lit_head(tc, hd) : NULL;
    if (!adt) {
        check_values(tc, e);
        e->ty = ty_err_of(tc);
        return tc_err(tc, e->pos, E_308,
                      "struct literal head '%s' is not a struct type",
                      hd ? tyctx_sym_str(tc->tctx, hd->name) : "?");
    }
    if (has_err(adt)) {
        check_values(tc, e);
        return set_err(tc, e, ty_prune(adt));
    }
    gen = decl_generics(hd);
    if (gen && gen->params.n) {
        const Type *inst = agg_inst_ty(tc, hd, gen, e->a, e->pos, ex);

        if (has_err(inst)) {
            type_head_exprs(tc, e->a, inst);
            check_values(tc, e);
            return set_err(tc, e, ty_prune(inst));
        }
        adt = inst;
    } else if (e->a->kind == HX_CALL && e->a->list.n) {
        tc_err(tc, e->pos, E_300,
               "`%s` is not generic and takes no type or constant arguments",
               tyctx_sym_str(tc->tctx, hd->name));
        type_head_exprs(tc, e->a, ty_err_of(tc));
        check_values(tc, e);
        return set_err(tc, e, ty_err_of(tc));
    }
    type_head_exprs(tc, e->a, adt);
    decl = adt->decl;
    if (!is_agg(adt) ||
        (decl->kind != DK_STRUCT && decl->kind != DK_UNION)) {
        check_values(tc, e);
        e->ty = ty_err_of(tc);
        ty_str_buf(tc->tctx, ty_prune(adt), ts, sizeof ts);
        return tc_err(tc, e->pos, E_300,
                      "'%s' is not a struct or union type", ts);
    }

    {
        bool has_tail = (e->flags2 & (uint32_t)F2_STRUCT_DEFAULTS) != 0;
        bool has_base = e->b != NULL;
        bool base_all_visible = true;
        bool has_any_default = false;
        bool bad = false;
        bool priv_reported = false;
        uint32_t orig_n = e->list.n;
        uint32_t out_n;
        HirExpr **ov = NULL;
        Sym *on = NULL;

        if (decl->kind == DK_UNION && (has_tail || has_base)) {
            tc_err(tc, e->pos, E_300,
                   "'..' and '..base' are only allowed on struct literals, not unions");
            check_values(tc, e);
            if (has_base)
                (void)check_expr(tc, e->b, NULL);
            return set_err(tc, e, ty_err_of(tc));
        }

        n = field_count(adt);
        for (uint32_t i = 0; i < n; i++) {
            HirDef *f = field_at(adt, i);

            if (f && f->as.field.default_expr)
                has_any_default = true;
        }

        if (e->list.n && !e->fnames) {
            check_values(tc, e);
            if (has_base)
                (void)check_expr(tc, e->b, NULL);
            e->ty = ty_err_of(tc);
            return tc_err(tc, e->pos, E_399,
                          "positional struct literal fields are not implemented");
        }
        for (uint32_t i = 0; i < orig_n; i++) {
            Sym name = e->fnames[i];
            uint32_t idx;

            if (!field_lookup(adt, name, &idx)) {
                report_no_field(tc, e->pos, name, adt);
                bad = true;
                continue;
            }
            {
                HirDef *f = field_at(adt, idx);
                if (f && !field_visible(tc, f, e->ast)) {
                    if (!priv_reported) {
                        report_private(tc, e->pos, name);
                        priv_reported = true;
                    }
                    bad = true;
                    continue;
                }
            }
            for (uint32_t j = 0; j < i; j++)
                if (e->fnames[j] == name) {
                    tc_err(tc, e->pos, E_300,
                           "field '%s' is given twice in the struct literal",
                           tyctx_sym_str(tc->tctx, name));
                    bad = true;
                    break;
                }
            ft = field_ty(tc, adt, idx);
            {
                bool prev_g = tc->in_ghost;
                if (field_at(adt, idx) && (field_at(adt, idx)->flags & DF_GHOST))
                    tc->in_ghost = true;
                if (ft) {
                    Expect fex;

                    fex.ty = ft;
                    fex.cx = CX_VALUE;
                    (void)check_expr(tc, e->list.v[i], &fex);
                    (void)tc_coerce(tc, e->list.v[i], ft);
                } else {
                    (void)check_expr(tc, e->list.v[i], NULL);
                }
                tc->in_ghost = prev_g;
            }
        }

        if (has_base) {
            Expect bex;

            bex.ty = adt;
            bex.cx = CX_VALUE;
            (void)check_expr(tc, e->b, &bex);
            if (e->b->ty && !has_err(e->b->ty))
                (void)tc_coerce(tc, e->b, adt);
            /* A functional update reads every field of the base, so outside
               the defining unit every field must be public. */
            for (uint32_t i = 0; i < n; i++) {
                HirDef *f = field_at(adt, i);

                if (f && !field_visible(tc, f, e->ast)) {
                    if (!priv_reported) {
                        report_private(tc, e->pos, f->name);
                        priv_reported = true;
                    }
                    base_all_visible = false;
                    bad = true;
                    break;
                }
            }
        }

        out_n = orig_n;
        if (n) {
            uint32_t cap = orig_n + n;
            ov = arena_alloc(tc->sema->arena, cap * sizeof *ov);
            on = arena_alloc(tc->sema->arena, cap * sizeof *on);
            if (orig_n) {
                memcpy(ov, e->list.v, orig_n * sizeof *ov);
                memcpy(on, e->fnames, orig_n * sizeof *on);
            }
        }
        if (has_base && base_all_visible && !bad) {
            /* Evaluate explicit fields first in source order, then destructure
               the base expression once via HP_STRUCT so ownership of omitted
               fields transfers cleanly and overwritten non-Copy fields drop. */
            HirScope *bs = scope_new(tc->sema, NULL, 4);
            HirBlock *blk = arena_alloc(tc->sema->arena, sizeof *blk);
            HirPat *spat = arena_alloc(tc->sema->arena, sizeof *spat);
            HirStmt *bst = arena_alloc(tc->sema->arena, sizeof *bst);
            HirExpr *lit;
            uint32_t nstmts = orig_n + 1;

            memset(blk, 0, sizeof *blk);
            blk->scope = bs;
            blk->pos = e->pos;
            blk->stmts.v = arena_alloc(tc->sema->arena, nstmts * sizeof *blk->stmts.v);
            blk->stmts.n = 0;

            for (uint32_t i = 0; i < orig_n; i++) {
                uint32_t idx = 0;
                HirDef *fld = field_lookup(adt, on[i], &idx) ? field_at(adt, idx) : NULL;

                if (fld && (fld->flags & DF_GHOST))
                    continue;
                if (ov[i] && ov[i]->ty && !has_err(ov[i]->ty)) {
                    char nbuf[32];
                    int nlen = snprintf(nbuf, sizeof nbuf, "sc_struct_f%u", i);
                    Sym fnm = intern(tc->names, nbuf, (size_t)nlen);
                    HirDef *ftmp = hdef_new(tc->sema, DK_LOCAL, fnm, e->pos, tc->unit);

                    ftmp->flags |= DF_GENERATED;
                    ftmp->ty = ov[i]->ty;
                    scope_declare(bs, ftmp);
                    blk->stmts.v[blk->stmts.n++] = mk_struct_let(tc, ftmp, ov[i], e->pos);
                    ov[i] = mk_struct_local_read(tc, ftmp, e->pos);
                }
            }

            memset(spat, 0, sizeof *spat);
            spat->kind = HP_STRUCT;
            spat->pos = e->pos;
            spat->ty = adt;
            spat->def = (HirDef *)decl;
            spat->n = n;
            if (n) {
                spat->kids = arena_alloc(tc->sema->arena, n * sizeof *spat->kids);
                spat->fnames = arena_alloc(tc->sema->arena, n * sizeof *spat->fnames);
            }

            for (uint32_t i = 0; i < n; i++) {
                HirDef *f = field_at(adt, i);
                bool given = false;
                const Type *fti = field_ty(tc, adt, i);
                HirPat *kpat = arena_alloc(tc->sema->arena, sizeof *kpat);

                memset(kpat, 0, sizeof *kpat);
                kpat->pos = e->pos;
                kpat->ty = fti;
                spat->fnames[i] = f ? f->name : 0;
                if (!f) {
                    kpat->kind = HP_WILD;
                    spat->kids[i] = kpat;
                    continue;
                }
                for (uint32_t j = 0; j < orig_n; j++)
                    if (on && on[j] == f->name) {
                        given = true;
                        break;
                    }
                if (given || (f->flags & DF_GHOST)) {
                    kpat->kind = HP_WILD;
                    spat->kids[i] = kpat;
                    continue;
                }
                {
                    char nbuf[32];
                    int nlen = snprintf(nbuf, sizeof nbuf, "sc_struct_u%u", i);
                    Sym unm = intern(tc->names, nbuf, (size_t)nlen);
                    HirDef *utmp = hdef_new(tc->sema, DK_LOCAL, unm, e->pos, tc->unit);

                    utmp->flags |= DF_GENERATED;
                    utmp->ty = fti;
                    scope_declare(bs, utmp);
                    kpat->kind = HP_BIND;
                    kpat->def = utmp;
                    spat->kids[i] = kpat;
                    ov[out_n] = mk_struct_local_read(tc, utmp, e->pos);
                    on[out_n] = f->name;
                    out_n++;
                }
            }

            memset(bst, 0, sizeof *bst);
            bst->kind = HS_LET;
            bst->pos = e->pos;
            bst->pat = spat;
            bst->init = e->b;
            blk->stmts.v[blk->stmts.n++] = bst;

            lit = arena_alloc(tc->sema->arena, sizeof *lit);
            *lit = *e;
            lit->b = NULL;
            lit->list.v = ov;
            lit->list.n = out_n;
            lit->fnames = on;
            lit->ty = adt;

            memset(e, 0, sizeof *e);
            e->kind = HX_BLOCK;
            e->pos = lit->pos;
            e->ast = lit->ast;
            e->hyg = lit->hyg;
            e->block = blk;
            blk->tail = lit;
            e->ty = adt;
            return adt;
        }
        for (uint32_t i = 0; i < n; i++) {
            HirDef *f = field_at(adt, i);
            bool given = false;

            if (!f)
                continue;
            for (uint32_t j = 0; j < orig_n; j++)
                if (e->fnames && e->fnames[j] == f->name) {
                    given = true;
                    break;
                }
            if (given || (f->flags & DF_GHOST))
                continue;
            if (has_base)
                continue;
            if (f->as.field.default_expr) {
                if (!has_tail) {
                    tc_err(tc, e->pos, E_301,
                           "field '%s' of '%s' has a default value; add `..` to omit it",
                           tyctx_sym_str(tc->tctx, f->name),
                           tyctx_sym_str(tc->tctx, decl->name));
                    bad = true;
                    continue;
                }
                {
                    Expect fex;
                    HirExpr *d = hir_expr_clone(tc->sema, f->as.field.default_expr);
                    const HirGenerics *prev_gen = tc->subst_gen;
                    const Type *const *prev_args = tc->subst_args;
                    uint32_t prev_nargs = tc->subst_nargs;

                    if (decl->as.agg.gen.params.n && adt->n && adt->kids) {
                        tc->subst_gen = &decl->as.agg.gen;
                        tc->subst_args = adt->kids;
                        tc->subst_nargs = adt->n;
                    }
                    fex.ty = field_ty(tc, adt, i);
                    fex.cx = CX_VALUE;
                    (void)check_expr(tc, d, &fex);
                    if (fex.ty && d->ty && !has_err(d->ty))
                        (void)tc_coerce(tc, d, fex.ty);
                    tc->subst_gen = prev_gen;
                    tc->subst_args = prev_args;
                    tc->subst_nargs = prev_nargs;
                    ov[out_n] = d;
                    on[out_n] = f->name;
                    out_n++;
                }
                continue;
            }
            if (!field_visible(tc, f, e->ast)) {
                if (!priv_reported) {
                    report_private(tc, e->pos, f->name);
                    priv_reported = true;
                }
                bad = true;
                continue;
            }
            if (has_tail) {
                tc_err(tc, e->pos, E_301,
                       "field '%s' of '%s' has no default value",
                       tyctx_sym_str(tc->tctx, f->name),
                       tyctx_sym_str(tc->tctx, decl->name));
                bad = true;
                continue;
            }
            if (has_any_default) {
                tc_err(tc, e->pos, E_301,
                       "field '%s' of '%s' is missing; add `..` to use field defaults",
                       tyctx_sym_str(tc->tctx, f->name),
                       tyctx_sym_str(tc->tctx, decl->name));
                bad = true;
                continue;
            }
            {
                char what[256];
                const Type *ft = field_ty(tc, adt, i);
                const Type *pr = ft ? ty_prune(ft) : NULL;

                snprintf(what, sizeof what, "field '%s' of '%s'",
                         tyctx_sym_str(tc->tctx, f->name),
                         tyctx_sym_str(tc->tctx, decl->name));
                /* A cinclude'd C struct may carry callback function pointers;
                   an omitted (zero) callback means a null C function pointer. */
                if ((decl->flags & DF_CINCLUDE) != 0 && pr &&
                    (pr->kind == TY_FN ||
                     ((pr->kind == TY_CONST || pr->kind == TY_ARRAY) && pr->elem &&
                      ty_prune(pr->elem)->kind == TY_FN)))
                    continue;
                (void)tc_require_zeroable(tc, ft, e->pos, what);
            }
        }
        if (out_n != orig_n) {
            e->list.v = ov;
            e->list.n = out_n;
            e->fnames = on;
        }
        if (bad) {
            e->ty = ty_err_of(tc);
            return e->ty;
        }
    }
    return e->ty = adt;
}
