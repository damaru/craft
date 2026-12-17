#include "sema/sugar.h"

#include <string.h>

#include "base/codes.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/traits.h"

/* D04: the receiver adjustment of language.md §6.7 (Requirement 30).

   Every row below is one cell of the §6.7 receiver table.  The row states the
   adjustment the call applies to the receiver (an Adj step list) or the error
   code that rejects the cell, together with the milestone that reports it.
   `self: T` over `ref`/`mut` (E002, non-Copy only) and over `gc` (E001,
   non-Copy only) are M5's borrow checks; `self: mut` over a shared receiver
   (`const T`, `const own`, `ref`, `dyn_ref`) is E003 in M3.  Cells §6.7 does
   not list, and the `self: own` receiver that receives nothing owned, are
   E300 and name the declared mode.

   Rows, in §6.7 order:

     self: T      const/value, var/value        copy if Copy, else move
                  const/own, var/own           unbox: move T out, free alloc
                  ref, mut, dyn_ref, dyn_mut   copy *c if Copy, else E002/M5
                  gc                           copy *c if Copy, else E001/M5
                  dyn_own                      unbox like own
     self: ref(T) const/value, var/value        &c
                  ref, dyn_ref                 c (already shared)
                  mut, dyn_mut                 reborrow as ref
                  own, const/var own, gc, dyn_own   &*c (deref-borrow)
     self: own(T) const/var own, dyn_own        move c
                  every other form             E300/M3
     self: mut(T) var/value                     ^c
                  mut, dyn_mut                 reborrow as mut
                  var/own, dyn_own             ^*c (deref-borrow)
                  const/value, const/own,      E003/M3 (shared receiver)
                  ref, dyn_ref
                  gc                           E001/M5

   ADJ_BYVAL is the type-dependent "copy if Copy, else move" of the spec;
   recv_adjust resolves it to ADJ_COPY or ADJ_MOVE once T is known.  The dyn
   forms are the trait-object counterparts of ref/mut/own (sugar.h); §6.7
   names only dyn_ref under self: mut, so the remaining dyn cells follow their
   counterpart and the ambiguity is recorded in the D04 report. */

const RecvRow recv_table[] = {
    /* ---- self: T ---- */
    { RF_CONST_VALUE, SM_VALUE, { 1, { ADJ_BYVAL } }, 0, MS_NONE, false },
    { RF_VAR_VALUE,   SM_VALUE, { 1, { ADJ_BYVAL } }, 0, MS_NONE, false },
    { RF_CONST_OWN,   SM_VALUE, { 1, { ADJ_DEREF } }, 0, MS_NONE, false },
    { RF_VAR_OWN,     SM_VALUE, { 1, { ADJ_DEREF } }, 0, MS_NONE, false },
    { RF_REF,         SM_VALUE, { 1, { ADJ_COPY } },  E_002, MS_M5, true },
    { RF_MUT,         SM_VALUE, { 1, { ADJ_COPY } },  E_002, MS_M5, true },
    { RF_GC,          SM_VALUE, { 1, { ADJ_COPY } },  E_001, MS_M5, true },
    { RF_DYN_REF,     SM_VALUE, { 1, { ADJ_COPY } },  E_002, MS_M5, true },
    { RF_DYN_MUT,     SM_VALUE, { 1, { ADJ_COPY } },  E_002, MS_M5, true },
    { RF_DYN_OWN,     SM_VALUE, { 1, { ADJ_DEREF } }, 0, MS_NONE, false },

    /* ---- self: ref(T) ---- */
    { RF_CONST_VALUE, SM_REF,   { 1, { ADJ_REF } }, 0, MS_NONE, false },
    { RF_VAR_VALUE,   SM_REF,   { 1, { ADJ_REF } }, 0, MS_NONE, false },
    { RF_CONST_OWN,   SM_REF,   { 1, { ADJ_DEREF_REF } }, 0, MS_NONE, false },
    { RF_VAR_OWN,     SM_REF,   { 1, { ADJ_DEREF_REF } }, 0, MS_NONE, false },
    { RF_REF,         SM_REF,   { 1, { ADJ_NONE } }, 0, MS_NONE, false },
    { RF_MUT,         SM_REF,   { 1, { ADJ_REF } }, 0, MS_NONE, false },
    { RF_GC,          SM_REF,   { 1, { ADJ_DEREF_REF } }, 0, MS_NONE, false },
    { RF_DYN_REF,     SM_REF,   { 1, { ADJ_NONE } }, 0, MS_NONE, false },
    { RF_DYN_MUT,     SM_REF,   { 1, { ADJ_REF } }, 0, MS_NONE, false },
    { RF_DYN_OWN,     SM_REF,   { 1, { ADJ_DEREF_REF } }, 0, MS_NONE, false },

    /* ---- self: own(T) ---- */
    { RF_CONST_VALUE, SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_VAR_VALUE,   SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_CONST_OWN,   SM_OWN,   { 1, { ADJ_MOVE } }, 0, MS_NONE, false },
    { RF_VAR_OWN,     SM_OWN,   { 1, { ADJ_MOVE } }, 0, MS_NONE, false },
    { RF_REF,         SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_MUT,         SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_GC,          SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_DYN_REF,     SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_DYN_MUT,     SM_OWN,   { 0, { 0 } }, E_300, MS_M3, false },
    { RF_DYN_OWN,     SM_OWN,   { 1, { ADJ_MOVE } }, 0, MS_NONE, false },

    /* ---- self: mut(T) ---- */
    { RF_CONST_VALUE, SM_MUT,   { 0, { 0 } }, E_003, MS_M3, false },
    { RF_VAR_VALUE,   SM_MUT,   { 1, { ADJ_MUT } }, 0, MS_NONE, false },
    { RF_CONST_OWN,   SM_MUT,   { 0, { 0 } }, E_003, MS_M3, false },
    { RF_VAR_OWN,     SM_MUT,   { 1, { ADJ_DEREF_MUT } }, 0, MS_NONE, false },
    { RF_REF,         SM_MUT,   { 0, { 0 } }, E_003, MS_M3, false },
    { RF_MUT,         SM_MUT,   { 1, { ADJ_MUT } }, 0, MS_NONE, false },
    { RF_GC,          SM_MUT,   { 0, { 0 } }, E_001, MS_M5, false },
    { RF_DYN_REF,     SM_MUT,   { 0, { 0 } }, E_003, MS_M3, false },
    { RF_DYN_MUT,     SM_MUT,   { 1, { ADJ_MUT } }, 0, MS_NONE, false },
    { RF_DYN_OWN,     SM_MUT,   { 1, { ADJ_DEREF_MUT } }, 0, MS_NONE, false },

    /* 4 modes x 10 forms = 40 cells; terminator. */
    { RF_COUNT, SM_VALUE, { 0, { 0 } }, 0, MS_NONE, false },
};

const RecvRow *recv_row(RecvForm form, SelfMode mode) {
    for (const RecvRow *r = recv_table; r->form != RF_COUNT; r++)
        if (r->form == form && r->mode == mode)
            return r;
    return NULL;
}

/* ---- receiver classification ---- */

static bool is_method_value(const HirExpr *e) {
    return e && e->def && e->def->kind == DK_METHOD;
}

/* `p.f` / `p[i]` on `p: ref(...)` read through the shared borrow, so they are
   never an exclusive place (§10.4). */
static bool base_shared(const HirExpr *e) {
    const Type *t = (e && e->a) ? ty_prune(e->a->ty) : NULL;

    return t && t->kind == TY_REF;
}

static bool place_mutable(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL: {
        const Type *t = ty_prune(e->ty);

        /* An exclusive view (`mut(a, T)`) is itself a mutable place: a
           method parameter `self: mut(S)` or a `mut` binding can assign its
           fields and borrow them exclusively (§6.7, §10.4).  A binding is a
           `var` or its type carries the exclusive right; `ref`, `own` and
           `gc` do not become mutable by name alone. */
        if (t && t->kind == TY_MUT)
            return true;
        return e->def && (e->def->flags & DF_MUTABLE);
    }
    case HX_MEMBER:
        return !is_method_value(e) && !base_shared(e) && place_mutable(e->a);
    case HX_INDEX:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return !base_shared(e) && place_mutable(e->a);
    case HX_DEREF:
    case HK_DEREF_BI: {
        const Type *t = ty_prune(e->a ? e->a->ty : NULL);

        if (!t)
            return false;
        switch (t->kind) {
        case TY_MUT:
            return true;         /* reborrow of an exclusive view */
        case TY_OWN:
            /* `^p` needs `var p` (§10.4) and `const` on an own(T) is deep
               (§10.1): do not grant what the own place itself lacks. */
            return place_mutable(e->a);
        case TY_GC:
            return false;        /* §10.4: only `&g` is permitted */
        case TY_PTR:
            t = ty_prune(t->elem);
            return !(t && t->kind == TY_CONST);
        default:
            return false;
        }
    }
    case HK_TEMP:
        return true;
    default:
        return false;
    }
}

RecvForm recv_form(Tc *tc, const HirExpr *e, const Type *ty) {
    const Type *t = ty_prune(ty);

    (void)tc;
    if (!t)
        return place_mutable(e) ? RF_VAR_VALUE : RF_CONST_VALUE;
    switch (t->kind) {
    case TY_REF:
        return RF_REF;
    case TY_MUT:
        return RF_MUT;
    case TY_OWN:
        return place_mutable(e) ? RF_VAR_OWN : RF_CONST_OWN;
    case TY_GC:
        return RF_GC;
    case TY_DYN:
        switch (t->aux & 3) {
        case DYN_REF: return RF_DYN_REF;
        case DYN_MUT: return RF_DYN_MUT;
        default:      return RF_DYN_OWN;
        }
    default:
        return place_mutable(e) ? RF_VAR_VALUE : RF_CONST_VALUE;
    }
}

SelfMode self_mode_of(const HirDef *method) {
    const Type *t = NULL;

    if (!method)
        return SM_VALUE;
    if (method->ty && method->ty->kind == TY_FN && method->ty->n)
        t = method->ty->kids[0];
    if (!t && method->kind == DK_METHOD && method->as.fn.params.n &&
        method->as.fn.params.v[0])
        t = method->as.fn.params.v[0]->ty;
    t = ty_prune(t);
    if (!t)
        return SM_VALUE;
    switch (t->kind) {
    case TY_REF: return SM_REF;
    case TY_MUT: return SM_MUT;
    case TY_OWN: return SM_OWN;
    default:     return SM_VALUE;
    }
}

/* ---- adjustment rewriting ---- */

static const char *mode_name(SelfMode m) {
    switch (m) {
    case SM_REF: return "self: ref(T)";
    case SM_MUT: return "self: mut(T)";
    case SM_OWN: return "self: own(T)";
    default:     return "self: T";
    }
}

static const char *form_name(RecvForm f) {
    switch (f) {
    case RF_CONST_VALUE: return "const T";
    case RF_VAR_VALUE:   return "var T";
    case RF_CONST_OWN:   return "const own(T)";
    case RF_VAR_OWN:     return "var own(T)";
    case RF_REF:         return "ref(T)";
    case RF_MUT:         return "mut(T)";
    case RF_GC:          return "gc(T)";
    case RF_DYN_REF:     return "dyn_ref";
    case RF_DYN_MUT:     return "dyn_mut";
    case RF_DYN_OWN:     return "dyn_own";
    default:             return "?";
    }
}

static const Region *elided(Tc *tc) {
    return region_elided(tc->tctx);
}

static HirExpr *clone_expr(Tc *tc, const HirExpr *src) {
    HirExpr *n = hexpr_new(tc->sema, (HirExprKind)src->kind, src->pos);

    *n = *src;
    return n;
}

static void become(HirExpr *e, uint32_t kind) {
    Pos pos = e->pos;
    uint32_t hyg = e->hyg;
    const Node *ast = e->ast;

    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->pos = pos;
    e->hyg = hyg;
    e->ast = ast;
}

static HirCore *mk_core(Tc *tc) {
    HirCore *c = arena_alloc(tc->sema->arena, sizeof *c);

    memset(c, 0, sizeof *c);
    return c;
}

static void set_use(HirExpr *e, bool copy) {
    e->flags2 = (e->flags2 & ~(uint32_t)F2_USE_MASK) |
                (copy ? (uint32_t)F2_USE_COPY : (uint32_t)F2_USE_MOVE);
}

/* A trait object has no structural pointee in M3; M4 owns its representation,
   so the borrow steps leave a dyn_* receiver expression unchanged.  (M4d's
   trait-object dispatch in dyn_check.c reborrows the object itself per
   generics.md §5 before this table runs.) */
static const Type *as_borrow(Tc *tc, HirExpr *e, bool excl, const Type *cur) {
    HirExpr *op;
    HirCore *c;
    const Type *elem = cur;

    if (cur && cur->kind == TY_DYN)
        return cur;
    op = clone_expr(tc, e);
    become(e, HK_BORROW_CORE);
    e->a = op;
    if (elem && (elem->kind == TY_MUT || elem->kind == TY_REF ||
                 elem->kind == TY_OWN || elem->kind == TY_GC))
        elem = elem->elem;
    e->ty = excl ? ty_mut(tc->tctx, elided(tc), elem)
                 : ty_ref(tc->tctx, elided(tc), elem);
    c = mk_core(tc);
    c->kind = HK_BORROW_CORE;
    c->u.borrow.excl = excl;
    c->u.borrow.temp = false;
    c->u.borrow.origin = BO_RECV;
    e->ext = c;
    return e->ty;
}
static const Type *as_deref(Tc *tc, HirExpr *e, const Type *cur) {
    HirExpr *op;
    HirCore *c;
    const Type *ty;

    if (cur && cur->kind == TY_DYN)
        return cur;
    ty = cur ? cur->elem : NULL;
    op = clone_expr(tc, e);
    become(e, HK_DEREF_BI);
    e->a = op;
    e->ty = ty;
    c = mk_core(tc);
    c->kind = HK_DEREF_BI;
    c->u.deref.kind = cur ? (TyKind)cur->kind : TY_ERR;
    e->ext = c;
    return ty;
}

/* The pointee for the implicit `*c` of a `self: T` cell; NULL when the type
   has no structural pointee (a trait object). */
static const Type *pointee(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return NULL;
    switch (t->kind) {
    case TY_REF:
    case TY_MUT:
    case TY_OWN:
    case TY_GC:
        return t->elem;
    default:
        return NULL;
    }
}

static bool receiver_borrow(const Type *t) {
    t = ty_prune(t);
    return t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_GC ||
                 t->kind == TY_DYN);
}

const Type *recv_adjust(Tc *tc, HirExpr *e, const Type *recv, SelfMode mode,
                        const Expect *ex, bool *m5) {
    RecvForm form;
    const RecvRow *row;
    const Type *cur;
    bool deref_first;

    (void)ex;
    if (!tc || !e)
        return NULL;
    form = recv_form(tc, e, recv);
    row = recv_row(form, mode);
    cur = ty_prune(recv);
    if (!cur || (cur->flags & TF_HAS_ERR))
        return ty_err(tc->tctx);

    if (!row) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399,
                      "no receiver table row for %s with %s",
                      mode_name(mode), form_name(form));
    }

    if (row->err) {
        bool reject = true;

        if (row->err_unless_copy) {
            const Type *pt = pointee(cur);

            reject = !(pt && ty_is_copy(tc->tctx, pt));
        }
        if (reject && row->err_ms == MS_M5) {
            /* M5 owns the check: no M3 diagnostic, but the receiver must
               still be typed as the call expects it so the tree is well
               formed and check_call sees a matching argument. */
            const Type *pt = pointee(cur);

            if (m5)
                *m5 = true;
            if (!pt)
                return e->ty = cur;
            if (mode == SM_MUT)
                return e->ty = ty_mut(tc->tctx, elided(tc), pt);
            if (mode == SM_REF)
                return e->ty = ty_ref(tc->tctx, elided(tc), pt);
            return e->ty = pt;
        }
        if (reject) {
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, row->err,
                          "%s cannot take a receiver of form '%s'",
                          mode_name(mode), form_name(form));
        }
    }

    /* A `self: T` call on a borrow/gc receiver copies or moves *c; the table
       row names the copy, and the deref is implicit. */
    deref_first = mode == SM_VALUE && receiver_borrow(cur);

    for (uint8_t i = 0; i < row->adj.n; i++) {
        AdjStep s = row->adj.step[i];

        if (deref_first && (s == ADJ_COPY || s == ADJ_BYVAL)) {
            cur = as_deref(tc, e, cur);
            deref_first = false;
        }
        switch (s) {
        case ADJ_NONE:
            break;
        case ADJ_BYVAL: {
            bool copy = cur && ty_is_copy(tc->tctx, cur);

            set_use(e, copy);
            break;
        }
        case ADJ_COPY:
            set_use(e, true);
            break;
        case ADJ_MOVE:
            set_use(e, false);
            break;
        case ADJ_REF:
            cur = as_borrow(tc, e, false, cur);
            break;
        case ADJ_MUT:
            cur = as_borrow(tc, e, true, cur);
            break;
        case ADJ_DEREF:
            cur = as_deref(tc, e, cur);
            if (mode == SM_VALUE)
                set_use(e, false);
            break;
        case ADJ_DEREF_REF:
            cur = as_deref(tc, e, cur);
            cur = as_borrow(tc, e, false, cur);
            break;
        case ADJ_DEREF_MUT:
            cur = as_deref(tc, e, cur);
            cur = as_borrow(tc, e, true, cur);
            break;
        case ADJ_VIEW:
            /* array-to-slice view: the expression itself does not change */
            break;
        case ADJ_USER_DEREF:
            cur = as_deref(tc, e, cur);
            break;
        }
    }
    e->ty = cur;
    return cur;
}
