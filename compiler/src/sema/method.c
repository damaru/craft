#include "sema/tc.h"


#include <string.h>

#include "base/codes.h"
#include <stdio.h>

#include "caps/caps.h"
#include "driver/target.h"
#include "dyn_check.h"
#include "sema/hir_core.h"
#include "sema/prelude.h"
#include "sema/resolve.h"
#include "sema/sema.h"
#include "sema/scope.h"
#include "sema/sugar.h"
#include "sema/traits.h"
#include "syntax/ast.h"

/* typeck D05: method calls (language.md §6.5-§6.7, Q128, Q155, Q166, Q175).

   `x.m(a...)` is sugar for the qualified call `T.m(adj(x), a...)`: this file
   finds `m` on the receiver's type, applies D04's §6.7 receiver adjustment
   (`recv_adjust`) and rewrites the HX_CALL node to the qualified call, which
   `check_call` then types like any other function call. A call written
   qualified (`T.m(x)`) is the same call with the receiver written out; it is
   rewritten to the unqualified call and gets no receiver adjustment.

   Lookup order: the receiver's own methods through the Q155 auto-deref chain
   (built-in wrappers and at most one user `Deref` step), then methods bound by
   a `implement` item of a protocol (queried through `tc_sat_query`), then the
   built-in `str` associated functions. vec/mask receivers use the table
   (`vec_method_lookup`) and have no HirDef, so they are typed directly here.
   A field with the same name wins (Q128); §6.7 already forbids such a name at
   the declaration, so this is a defensive check.

   An borrowck-owned receiver cell (E001/E002) is not an typeck error: the node gets
   F2_M5_RECV and a type that keeps the tree well formed, and borrowck reports it. */

/* A marker for a receiver whose §6.7 cell borrowck diagnoses. F2 bits are the type checker's;
   bit 5 is free and borrowck can claim it. */
enum { F2_M5_RECV = 1u << 5 };

static bool has_err(const Type *t) {
    return t && (t->kind == TY_ERR || (t->flags & TF_HAS_ERR));
}

static bool fn_kind(DefKind k) {
    return k == DK_FN || k == DK_METHOD || k == DK_FOREIGN_FN;
}

static Sym symbol(Tc *tc, const char *s) {
    return intern(tc->names, s, strlen(s));
}

static const char *sym_name(Tc *tc, Sym s) {
    return s ? tyctx_sym_str(tc->tctx, s) : "?";
}

/* The same test item_ty.c uses: the method was declared for this type, by an
   explicit self_ty when a signature was built or by the head of the AST. */
static bool method_of(const HirDef *m, const HirDef *it) {
    if (!m || m->kind != DK_METHOD)
        return false;
    if (m->as.fn.self_ty)
        return m->as.fn.self_ty == it;
    return m->ast && m->ast->kind == NK_FN && m->ast->a &&
           m->ast->a->kind == NK_TYPE_HEAD && m->ast->a->name == it->name;
}

/* ---- receiver types ---- */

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
        case TY_CONST:
            t = t->elem;
            continue;
        default:
            return t;
        }
    }
}

/* The raw pointer a receiver goes through, or NULL: the built-in
   borrow/owner steps are still peeled, but a `ptr(T)` is returned as it is
   so the failure path can name the explicit `(*p).m` fix. */
static const Type *raw_ptr_of(const Type *t) {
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
        case TY_PTR:
            return t;
        default:
            return NULL;
        }
    }
}

static bool field_present(Tc *tc, const Type *t, Sym name) {
    const HirDef *d;

    (void)tc;
    t = peel(t);
    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    d = (const HirDef *)t->decl;
    if (d->kind != DK_STRUCT && d->kind != DK_UNION)
        return false;
    for (uint32_t i = 0; i < d->as.agg.fields.n; i++)
        if (d->as.agg.fields.v[i] && d->as.agg.fields.v[i]->name == name)
            return true;
    return false;
}

/* One built-in auto-deref step of Q155. Arrays are viewed as shared slices;
   method lookup only needs the element type's methods, so the slice's own
   type is used for the rest of the chain. A raw `ptr(T)` is not a step
   (language.md §7.2): `p.m` on a raw pointer is E200 with the
   `(*p).m` suggestion. */
static const Type *builtin_step(Tc *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return NULL;
    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
        return ty_prune(t->elem);
    case TY_ARRAY:
        return ty_slice(tc->tctx, region_elided(tc->tctx), t->elem, false);
    default:
        return NULL;
    }
}

static HirDef *inherent_on(Tc *tc, const Type *t, Sym name) {
    const HirDef *decl;
    HirUnit *u;

    t = ty_prune(t);
    if (!t)
        return NULL;
    if (t->kind == TY_PRIM && tc && tc->sema) {
        const char *pn = prim_name(t->prim);
        Sym psym = pn ? intern(tc->sema->in, pn, strlen(pn)) : 0;
        const HirDef *pdef = psym ? prelude_prim(tc->sema, psym) : NULL;

        if (!pdef)
            return NULL;
        for (uint32_t mi = 0; mi < tc->sema->nmods; mi++) {
            Module *m = tc->sema->mods[mi];

            if (!m || !m->provided || !m->unit)
                continue;
            for (uint32_t i = 0; i < m->unit->items.n; i++) {
                HirDef *d = m->unit->items.v[i];

                if (d && d->name == name && method_of(d, pdef))
                    return d;
            }
        }
        return NULL;
    }
    if (t->kind != TY_ADT || !t->decl)
        return NULL;
    decl = genh_canon_def((const HirDef *)t->decl);
    u = decl->unit;
    if (!u)
        return NULL;
    for (uint32_t i = 0; i < u->items.n; i++) {
        HirDef *m = u->items.v[i];

        if (m && m->name == name && method_of(m, decl))
            return m;
    }
    return NULL;
}

/* The bound operation of an implementation. Source `implement` items keep their
   `const op = f;` members in the AST (D13's host does not build sat.ops yet),
   so when the host has no op record the member's path is resolved directly. */
static HirDef *bound_op(Tc *tc, const HirDef *sat, Sym name) {
    const HirDef *op = tc_sat_op(tc, sat, name);

    if (op)
        return (HirDef *)(void *)op;
    if (!tc->sema || !sat->ast || !sat->ast->list2.n || !sat->unit)
        return NULL;
    for (uint32_t i = 0; i < sat->ast->list2.n; i++) {
        const Node *m = sat->ast->list2.v[i];
        ResolvedPath rp;

        if (!m || m->kind != NK_CONST || m->name != name || !m->b)
            continue;
        if (m->b->kind != NK_IDENT && m->b->kind != NK_PATH)
            return NULL;
        memset(&rp, 0, sizeof rp);
        if (resolve_path(tc->sema, sat->unit->scope, UINT32_MAX, m->b, &rp) == 0 &&
            rp.def && fn_kind(rp.def->kind))
            return rp.def;
        return NULL;
    }
    return NULL;
}

static HirDef *satisfy_on(Tc *tc, const Type *t, Sym name) {
    HirUnit *units[2 + 64];
    uint32_t nu = 0, i, u;
    const HirDef *decl;

    if (!tc || !tc->sema)
        return NULL;
    /* The unit under check first (source implementations), then the type's
       unit and its source unit (an imported type's declaration stub lives
       in a stub unit whose module still points at the source), then every
       loaded module: an implementation is a program-wide fact, and the type
       that owns one may live in a third unit such as std/error's
       Error(Cancelled) for a prelude type. */
    if (tc->unit)
        units[nu++] = tc->unit;
    decl = (t && t->kind == TY_ADT) ? (const HirDef *)t->decl : NULL;
    if (decl && decl->unit) {
        units[nu++] = decl->unit;
        if (decl->unit->mod && decl->unit->mod->unit &&
            decl->unit->mod->unit != decl->unit &&
            nu < sizeof units / sizeof units[0])
            units[nu++] = decl->unit->mod->unit;
    }
    for (i = 0; i < tc->sema->nmods && nu < sizeof units / sizeof units[0]; i++) {
        HirUnit *mu = tc->sema->mods[i] ? tc->sema->mods[i]->unit : NULL;

        if (!mu)
            continue;
        for (u = 0; u < nu; u++)
            if (units[u] == mu)
                break;
        if (u == nu)
            units[nu++] = mu;
    }
    for (u = 0; u < nu; u++) {
        HirUnit *unit = units[u];

        if (!unit)
            continue;
        for (i = 0; i < unit->items.n; i++) {
            HirDef *s = unit->items.v[i];
            const Type *args[1];
            const Type *const *out = NULL;
            const void *hit = NULL;
            HirDef *op;

            if (!s || s->kind != DK_SATISFY || !s->as.sat.req ||
                s->as.sat.args.n != 1)
                continue;
            args[0] = t;
            if (tc_sat_query(tc, s->as.sat.req, args, 1, &out, &hit) != SAT_MATCH)
                continue;
            /* The level-0 host answers with the `implement` item itself
               (`hit == s`) and keeps its bindings in the AST; the table-backed
               generics host answers with a `Sat *` and binds the operation there.
               `hit != s` was treated as "another implementation matched", so as
               soon as the generics stage's host was installed (any generic item, or a
               protocol operation with a lifetime parameter) every method
               bound by a `implement` was E200. */
            op = (HirDef *)tc_sat_op(tc, hit, name);
            if (!op && hit == (const void *)s)
                op = bound_op(tc, s, name);
            if (op)
                return op;
        }
    }
    return NULL;
}

typedef struct MethodHit {
    HirDef *def;
    const Type *ty;                 /* the type the method was found on */
    bool user;                      /* the chain used the one user Deref step */
} MethodHit;

static bool find_method(Tc *tc, const Type *recv, Sym name, MethodHit *hit) {
    const Type *t = ty_prune(recv);
    bool user = false;

    if (!t || has_err(t))
        return false;
    for (;;) {
        HirDef *m = inherent_on(tc, t, name);

        if (!m)
            m = satisfy_on(tc, t, name);
        if (m) {
            hit->def = m;
            hit->ty = t;
            hit->user = user;
            return true;
        }
        {
            const Type *next = builtin_step(tc, t);

            if (next) {
                t = next;
                continue;
            }
        }
        if (!user) {
            const Type *u = NULL;

            if (autoderef_deref(tc, t, &u) && u && ty_prune(u) != t) {
                t = ty_prune(u);
                user = true;
                continue;
            }
        }
        return false;
    }
}

HirDef *method_lookup(Tc *tc, const Type *recv, Sym name, Pos at) {
    MethodHit hit;

    (void)at;
    if (!tc || !name)
        return NULL;
    memset(&hit, 0, sizeof hit);
    return find_method(tc, recv, name, &hit) ? hit.def : NULL;
}

/* ---- receiver rewrite for the user Deref step ---- */

static HirExpr *deref_node(Tc *tc, HirExpr *cur, const Type *next) {
    HirExpr *e;
    HirCore *c;

    e = hexpr_new(tc->sema, (HirExprKind)HK_DEREF_BI, cur->pos);
    e->a = cur;
    e->ty = next;
    c = arena_alloc(tc->sema->arena, sizeof *c);
    memset(c, 0, sizeof *c);
    c->kind = HK_DEREF_BI;
    c->u.deref.kind = TY_REF;
    e->ext = c;
    return e;
}

/* Walk from the receiver's type to the type the method was found on, making
   the user Deref step a `*g` place and each built-in wrapper an ordinary
   deref, so recv_adjust can then apply the §6.7 cell to the resolved place. */
static HirExpr *deref_to(Tc *tc, HirExpr *recv, const Type *to) {
    const Type *t = ty_prune(recv->ty);
    bool user = false;

    for (uint32_t guard = 0; guard < 8; guard++) {
        const Type *next = builtin_step(tc, t);

        if (next) {
            recv = deref_node(tc, recv, ty_prune(next));
            t = ty_prune(next);
        } else if (!user) {
            const Type *u = NULL;

            if (!autoderef_deref(tc, t, &u) || !u || ty_prune(u) == t)
                break;
            {
                HirExpr *p = deref_place_call(tc, recv, recv->pos);

                if (p && p->ty) {
                    recv = p;
                    t = ty_prune(p->ty);
                } else {
                    recv = deref_node(tc, recv, ty_prune(u));
                    t = ty_prune(u);
                }
            }
            user = true;
        } else {
            break;
        }
        if (t == to)
            return recv;
    }
    return recv;
}

/* ---- receiver table and the borrowck cells ---- */

/* A cell whose diagnostic belongs to borrowck is recorded on the node and typed as
   the call would type it, so borrowck can report it later without an typeck error.
   recv_adjust reports the borrowck-owned cell through its m5 out-parameter. */
static const Type *adjust_receiver(Tc *tc, HirExpr *recv, const Type *rt,
                                   SelfMode mode, const Expect *ex) {
    bool m5 = false;
    const Type *t = recv_adjust(tc, recv, rt, mode, ex, &m5);

    if (m5)
        recv->flags2 |= F2_M5_RECV;
    return t;
}

/* ---- builtin receivers ---- */

static const Type *vec_call(Tc *tc, HirExpr *e, Sym name, const Type *rt) {
    const VecMethod *vm = vec_method_lookup(name);
    const Type *r;

    if (!vm)
        return NULL;
    r = vm->check(tc, e, rt);
    e->a->ty = r ? r : ty_err(tc->tctx);
    return e->ty = r ? r : ty_err(tc->tctx);
}

/* `str.from_bytes(b)`: the unchecked byte view (Q166). typeck has no
   prelude declaration for it, so the one built-in associated function is
   recognised by name. */
static const Type *str_associated(Tc *tc, HirExpr *e, HirDef *head, Sym name) {
    const char *n = head ? sym_name(tc, head->name) : "";
    const Type *a;

    if (strcmp(n, "str") != 0 || name != symbol(tc, "from_bytes"))
        return NULL;
    if (e->list.n != 1) {
        e->a->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300,
                      "str.from_bytes expects 1 argument, found %u",
                      (unsigned)e->list.n);
    }
    a = check_expr(tc, e->list.v[0], NULL);
    if (!a || has_err(a)) {
        e->a->ty = ty_err(tc->tctx);
        return e->ty = ty_err(tc->tctx);
    }
    a = ty_prune(a);
    if (!(a->kind == TY_SLICE || a->kind == TY_SLICE_MUT || a->kind == TY_ARRAY) ||
        !(a->elem && ty_is_prim(a->elem, P_U8))) {
        char ts[160];

        ty_str_buf(tc->tctx, a, ts, sizeof ts);
        e->a->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_300,
                      "str.from_bytes expects a u8 slice, found '%s'", ts);
    }
    e->a->ty = ty_str(tc->tctx, region_elided(tc->tctx));
    return e->ty = ty_str(tc->tctx, region_elided(tc->tctx));
}

static HirDef *ctor_associated(Tc *tc, HirDef *head, Sym name) {
    if (!tc || !head || head->kind != DK_CTOR || !tc->sema)
        return NULL;
    return resolve_ctor_member(tc->sema, head->name, name);
}

/* ---- the call ---- */

static const Type *type_of_head(Tc *tc, HirDef *d) {
    const char *n;

    d = (HirDef *)genh_canon_def(d);
    switch (d->kind) {
    case DK_STRUCT: return tc_item_struct(tc, d);
    case DK_UNION:  return tc_item_union(tc, d);
    case DK_ENUM:   return tc_item_enum(tc, d);
    case DK_ALIAS:  return tc_item_alias(tc, d);
    case DK_PRIM:
        n = sym_name(tc, d->name);
        if (strcmp(n, "str") == 0)
            return ty_str(tc->tctx, region_elided(tc->tctx));
        {
            PrimKind pk;

            if (prim_by_name(n, strlen(n), &pk))
                return ty_prim(tc->tctx, pk);
        }
        return NULL;
    default:
        return NULL;
    }
}

/* Prepend the adjusted receiver to the argument list, making the callee the
   qualified function item. This is the sugar elimination of §6.7. */
static void rewrite(Tc *tc, HirExpr *e, HirDef *def, HirExpr *recv) {
    HirExpr *callee = e->a;
    HirExprs list;
    uint32_t n = e->list.n;

    callee->kind = HX_QUAL;
    callee->def = def;
    callee->ty = def->ty;
    callee->a = NULL;
    if (!recv)
        return;
    list.v = arena_alloc(tc->sema->arena, (n + 1) * sizeof *list.v);
    list.v[0] = recv;
    for (uint32_t i = 0; i < n; i++)
        list.v[i + 1] = e->list.v[i];
    list.n = n + 1;
    e->list = list;
}

/* A failing method call still has to leave its arguments checked: the
   verifier aborts on a reachable untyped node even after an error. */
static void type_args(Tc *tc, HirExpr *e) {
    for (uint32_t i = 0; i < e->list.n; i++)
        if (e->list.v[i])
            (void)check_expr(tc, e->list.v[i], NULL);
}

/* Whether a receiver expression is an index place rooted at a mutable
   binding. Such a receiver may need `IndexMut` when the method takes
   `self: mut(T)`, while read methods use `IndexRef`. */
static bool recv_root_mutable(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const HirDef *d = e->def;
        const Type *t = d && d->ty ? ty_prune(d->ty) : NULL;

        if (t && t->kind == TY_MUT)
            return true;
        return d && (d->flags & DF_MUTABLE) != 0;
    }
    case HX_MEMBER:
    case HK_FIELD_TUPLE:
        return recv_root_mutable(e->a);
    case HX_DEREF:
    case HK_DEREF_BI: {
        const Type *t = e->a ? ty_prune(e->a->ty) : NULL;

        return t && t->kind == TY_MUT;
    }
    default:
        return false;
    }
}

static bool recv_has_mutable_index(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INDEX:
    case HK_INDEX_BI:
        return recv_root_mutable(e->a);
    case HX_MEMBER:
    case HK_FIELD_TUPLE:
        return recv_has_mutable_index(e->a);
    default:
        return false;
    }
}

static bool recv_has_index(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_INDEX:
    case HK_INDEX_BI:
        return true;
    case HX_MEMBER:
    case HK_FIELD_TUPLE:
        return recv_has_index(e->a);
    default:
        return false;
    }
}

const Type *check_method_call(Tc *tc, HirExpr *e, const Expect *ex) {
    HirExpr *callee, *recv, *base;
    const Type *rt;
    MethodHit hit;
    const Type *ft;
    SelfMode mode;
    const Type *adj;

    if (!tc || !e || !e->a)
        return NULL;
    callee = e->a;
    base = callee->a;
    if (!callee->name || !base)
        return NULL;

    /* A qualified call `T.m(x)` or a type-application receiver
       `T(args).m(x)` (spec/language.md §6.7, spec/examples/map.craft): resolve
       on the type, no receiver adjustment. The parser reads `T(args)` as a
       call of the type head, so the base is an HX_CALL type expression. */
    if (tc_is_type_expr(base) &&
        (!(callee->kind == HX_QUAL && callee->def &&
           callee->def->kind == DK_METHOD) ||
         (base->def && base->def->kind == DK_CTOR))) {
        bool app = base->kind == HX_CALL || base->kind == HX_TYPE;
        HirDef *head = (base->kind == HX_CALL || base->kind == HX_TYPE)
                           ? (base->a ? (base->a->kind == HX_DEF || base->a->kind == HX_QUAL
                                             ? base->a->def : NULL)
                                      : NULL)
                           : base->def;
        const Type *tt = app ? tc_elab_type_expr(tc, base)
                             : type_of_head(tc, head);
        const Type *r;

        r = head ? str_associated(tc, e, head, callee->name) : NULL;
        if (r) {
            base->ty = tt ? tt : ty_err(tc->tctx);
            return r;
        }
        if (head && head->kind == DK_CTOR) {
            HirDef *m = ctor_associated(tc, head, callee->name);

            if (m) {
                char qname[128];
                const char *hn = sym_name(tc, head->name);
                const char *mn = sym_name(tc, callee->name);
                const TargetCfg *cfg = tc->sema ? tc->sema->opts.tcfg : NULL;

                snprintf(qname, sizeof qname, "%s.%s", hn ? hn : "?", mn ? mn : "?");
                (void)sig_callee(tc, m, e->pos);
                rewrite(tc, e, m, NULL);
                if (hn && strcmp(hn, "gc") == 0 && cfg &&
                    !target_cap(cfg, "HAS_GC"))
                    capmsg_e214(tc->diags, e->pos, qname,
                                CAPB(CAP_GC), cfg);
                if (app && tc->gen && tc->gen->type_app_call) {
                    const Type *tr = tc->gen->type_app_call(tc->gen->self, tc,
                                                            e, tt, ex);

                    if (tr)
                        return tr;
                }
                return check_call(tc, e, ex);
            }
        }
        if (!tt || has_err(tt))
            return NULL;
        base->ty = tt;
        memset(&hit, 0, sizeof hit);
        if (!find_method(tc, tt, callee->name, &hit)) {
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_200, "type '%s' has no method '%s'",
                          head ? sym_name(tc, head->name) : "?",
                          sym_name(tc, callee->name));
        }
        ft = fn_kind(hit.def->kind) ? sig_callee(tc, hit.def, e->pos)
                                    : NULL;
        if (!ft) {
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_399, "method '%s' has no signature",
                          sym_name(tc, callee->name));
        }
        if (hit.def->unit && !hir_unit_same(hit.def->unit, tc->unit) &&
            !(hit.def->flags & DF_PUB)) {
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_204,
                          "method '%s' is private to its unit",
                          sym_name(tc, callee->name));
        }
        rewrite(tc, e, hit.def, NULL);
        if (app && tc->gen && tc->gen->type_app_call) {
            const Type *tr = tc->gen->type_app_call(tc->gen->self, tc, e, tt, ex);

            if (tr)
                return tr;
        }
        return check_call(tc, e, ex);
    }

    recv = base;
    {
        const Expect *rexp = NULL;
        Expect rexc;

        /* An indexed receiver reads through `IndexRef` first; a mut receiver
           retries with `IndexMut` below. Ordinary receivers keep the default
           context so their use modes are unchanged. */
        if (recv_has_index(recv)) {
            rexc.ty = NULL;
            rexc.cx = CX_SHARED;
            rexp = &rexc;
        }
        rt = check_expr(tc, recv, rexp);
    }
    if (!rt)
        return NULL;
    if (has_err(rt)) {
        type_args(tc, e);
        callee->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    /* generics MD-2: a method call on a trait-object receiver is an operation of
       its protocol, dispatched through the vtable (generics.md §5). */
    {
        const Type *dt = ty_prune(rt);

        if (dt && dt->kind == TY_DYN) {
            const Type *dr = tc_dyn_method_call(tc, e, rt, callee->name);

            if (dr)
                return dr;
            return e->ty = ty_err(tc->tctx);
        }
    }

    /* Requirement 42: an abstract receiver resolves through the param route,
       which reports PU_METHOD and yields the adopted type (or NULL to fall
       through to the ordinary lookup). */
    {
        const Type *d = tc_param_route(tc, e, PU_METHOD, rt);

        if (d) {
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            return e->ty = d;
        }
    }
    {
        const Type *pt = ty_prune(rt);

        if (pt && (pt->kind == TY_VEC || pt->kind == TY_MASK)) {
            const Type *r;

            r = vec_call(tc, e, callee->name, pt);
            if (r)
                return r;
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_200, "type '%s' has no method '%s'",
                          sym_name(tc, pt->kind == TY_VEC ? symbol(tc, "vec")
                                                          : symbol(tc, "mask")),
                          sym_name(tc, callee->name));
        }
        if (field_present(tc, pt, callee->name))
            return NULL;             /* Q128: a field wins over a method */
        if (!pt || pt->kind == TY_VAR || pt->kind == TY_PARAM)
            return NULL;
    }

    memset(&hit, 0, sizeof hit);
    if (!find_method(tc, rt, callee->name, &hit)) {
        const Type *pt = peel(rt);
        char tn[160];

        if (!pt || pt->kind == TY_VAR || pt->kind == TY_PARAM)
            return NULL;
        /* a dynamic method call on a Dyn receiver with no static Dyn
           method falls back to runtime dispatch (dyn.md §3 rule 3). */
        if (tc->dyn && tc->dyn->method) {
            const Type *d = tc->dyn->method(tc->dyn->self, tc, e, rt,
                                            callee->name);

            if (d) {
                type_args(tc, e);
                callee->ty = ty_err(tc->tctx);
                return e->ty = d;
            }
        }
        if (raw_ptr_of(rt)) {
            /* (language.md §7.2): a raw pointer does not
               auto-dereference for a method call, and the diagnostic names
               the explicit form (AC-11.z). */
            ty_str_buf(tc->tctx, raw_ptr_of(rt), tn, sizeof tn);
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_200,
                          "cannot call method `%s` through raw pointer `%s`; "
                          "dereference explicitly with `(*p).%s()`",
                          sym_name(tc, callee->name), tn,
                          sym_name(tc, callee->name));
        }
        ty_str_buf(tc->tctx, pt, tn, sizeof tn);
        type_args(tc, e);
        callee->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_200, "type '%s' has no method '%s'",
                      tn, sym_name(tc, callee->name));
    }
    if (hit.def->unit && !hir_unit_same(hit.def->unit, tc->unit) &&
        !(hit.def->flags & DF_PUB)) {
        type_args(tc, e);
        callee->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_204, "method '%s' is private to its unit",
                      sym_name(tc, callee->name));
    }
    ft = fn_kind(hit.def->kind) ? sig_callee(tc, hit.def, e->pos) : NULL;
    if (!ft) {
        type_args(tc, e);
        callee->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "method '%s' has no signature",
                      sym_name(tc, callee->name));
    }
    mode = self_mode_of(hit.def);
    if (mode == SM_MUT && recv_has_mutable_index(recv) &&
        !tc_place_mutable(recv)) {
        Expect excl_ex;

        excl_ex.ty = NULL;
        excl_ex.cx = CX_EXCL;
        rt = check_expr(tc, recv, &excl_ex);
        if (!rt || has_err(rt)) {
            type_args(tc, e);
            callee->ty = ty_err(tc->tctx);
            e->ty = ty_err(tc->tctx);
            return e->ty;
        }
    }
    if (hit.user)
        recv = deref_to(tc, recv, hit.ty);
    rt = recv->ty;
    adj = adjust_receiver(tc, recv, rt, mode, ex);
    if (!adj || has_err(adj)) {
        type_args(tc, e);
        callee->ty = ty_err(tc->tctx);
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    rewrite(tc, e, hit.def, recv);
    return check_call(tc, e, ex);
}
