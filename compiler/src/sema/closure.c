#include "sema/tc.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "sema/closure.h"
#include "sema/sema.h"

/* M3c C10: closure literals (§4.6, §7.6, §9.5, Q84, Q123).
   The parameter and result types come from the expected closure or function
   type when there is one, else from the written parameter and result types,
   else from the body.  The body is typed in place with the enclosing Infer:
   a closure is a nested expression, not a separate body, so a fresh Infer
   would strand the inference variables of the context it is checked against.
   The closure kind comes from the expected type when the context names one
   (`box`/`gc.new` or an annotated binding) and otherwise from the capture set.
   The capture analysis itself is C09's capture.c; if it is not linked yet the
   implicit-list path reports the gap instead of reimplementing it. */

/* C09 owns capture_analyze and capture_free (capture.c).  These references
   used to be weak so that the C10 worktree could build without capture.c.
   That left `capture_analyze` an undefined weak symbol in safec: because
   libcomp.a is a static archive and the only reference was weak, the linker
   never pulled capture.o in, so implicit capture analysis silently never
   ran and every E018/E300 capture diagnostic was dead code.  A strong
   reference forces the object to be linked. */

static bool has_err(const Type *t) {
    return t && (t->flags & TF_HAS_ERR);
}

static const Type *void_ty(Tc *tc) {
    return tc->tctx ? ty_prim(tc->tctx, P_VOID) : NULL;
}

/* The function type behind a callable value, as in call.c: TY_FN itself or one
   of the four closure constructors applied to TY_FN (Q123). */
static const Type *fn_part(const Type *t) {
    t = ty_prune(t);
    if (!t)
        return NULL;
    if (t->kind == TY_FN)
        return t;
    if (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_OWN ||
        t->kind == TY_GC) {
        const Type *u = ty_prune(t->elem);

        if (u && u->kind == TY_FN)
            return u;
    }
    return NULL;
}

/* The kind named by an expected closure type; false for a plain function type
   or for anything that is not a closure. */
static bool ctx_kind(const Type *want, ClosureKind *kind, const Type **fn) {
    want = ty_prune(want);
    *fn = NULL;
    if (!want)
        return false;
    switch (want->kind) {
    case TY_FN:
        *kind = CLK_PLAIN;
        *fn = want;
        return true;
    case TY_REF:
        *kind = CLK_REF;
        break;
    case TY_MUT:
        *kind = CLK_MUT;
        break;
    case TY_OWN:
        *kind = CLK_OWN;
        break;
    case TY_GC:
        *kind = CLK_GC;
        break;
    default:
        return false;
    }
    *fn = fn_part(want);
    return *fn != NULL;
}

static ClosureKind combine(bool ref, bool mut, bool move) {
    if (mut)
        return CLK_MUT;
    if (move)
        return CLK_OWN;
    if (ref)
        return CLK_REF;
    return CLK_PLAIN;
}

/* C10 kind selection (R2-7): no capture is a plain function value; a shared
   capture is a stack closure; a write or `^` capture needs exclusive access;
   a by-value capture of a non-Copy value is an owned environment.  C09's
   analysis already turns Copy values into CM_COPY, so a CM_MOVE is by
   definition the non-Copy case. */
ClosureKind capture_kind(const CaptureSet *cs) {
    bool ref = false, mut = false, move = false;

    if (!cs)
        return CLK_PLAIN;
    for (size_t i = 0; i < cs->v.n; i++) {
        switch (cs->v.v[i].mode) {
        case CM_SHARED:
            ref = true;
            break;
        case CM_EXCLUSIVE:
            mut = true;
            break;
        case CM_MOVE:
            move = true;
            break;
        default:
            break;
        }
    }
    return combine(ref, mut, move);
}

/* The same classification over a written `use [...]` list, whose modes are
   HCAP_REF/HCAP_MUT/HCAP_MOVE (the builder translated the parser's CAP_*). */
static ClosureKind written_kind(const HirCapture *caps, uint32_t n) {
    bool ref = false, mut = false, move = false;

    for (uint32_t i = 0; i < n; i++) {
        switch (caps[i].mode) {
        case HCAP_REF:
            ref = true;
            break;
        case HCAP_MUT:
            mut = true;
            break;
        case HCAP_MOVE:
            move = true;
            break;
        default:
            break;
        }
    }
    return combine(ref, mut, move);
}

/* Copy C09's analysis onto the node so M5 reads the capture set with modes
   (§7.6, Requirement 28). */
static void record_caps(Tc *tc, HirExpr *e, const CaptureSet *cs) {
    if (!tc->sema || !tc->sema->arena || cs->v.n == 0)
        return;
    e->caps = arena_alloc(tc->sema->arena, cs->v.n * sizeof *e->caps);
    e->ncaps = 0;
    for (size_t i = 0; i < cs->v.n; i++)
        e->caps[e->ncaps++] = *hir_capture_new(tc->sema, cs->v.v[i].var,
                                               (int)cs->v.v[i].mode,
                                               cs->v.v[i].pos);
}

static bool listed(const HirCapture *caps, uint32_t n, const HirDef *var) {
    for (uint32_t i = 0; i < n; i++)
        if (caps[i].var == var)
            return true;
    return false;
}

static const Type *mk_closure_ty(Tc *tc, ClosureKind kind,
                                 const Type *const *params, uint32_t n,
                                 const Type *ret) {
    const Type *fn = ty_fn(tc->tctx, params, n, ret, 0);

    switch (kind) {
    case CLK_REF:
        return ty_ref(tc->tctx, region_elided(tc->tctx), fn);
    case CLK_MUT:
        return ty_mut(tc->tctx, region_elided(tc->tctx), fn);
    case CLK_OWN:
        return ty_own(tc->tctx, fn);
    case CLK_GC:
        return ty_gc(tc->tctx, fn);
    default:
        return fn;
    }
}

const Type *check_closure(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *want, *fn = NULL, *ret = NULL, *bodyt = NULL;
    const Type **pv;
    ClosureKind kind = CLK_PLAIN;
    bool have_ctx = false, bad = false, have_cs = false;
    CaptureSet cs = { { NULL, 0, 0 } };
    const Expect *ex0;
    uint32_t loop0, defer0, n;
    Expect bex;

    if (!tc || !e)
        return NULL;
    if (!tc->tctx || !tc->sema || !tc->sema->arena)
        return NULL;

    n = e->params.n;
    pv = arena_alloc(tc->sema->arena, (n ? n : 1) * sizeof *pv);

    want = ex ? ex->ty : NULL;
    if (want && !has_err(want))
        have_ctx = ctx_kind(want, &kind, &fn);

    /* Parameters: the expected function type first, then the written type. */
    for (uint32_t i = 0; i < n; i++) {
        HirDef *p = e->params.v[i];
        const Type *pt = NULL;

        if (fn && i < fn->n)
            pt = fn->kids[i];
        else if (p && p->as.local.ty)
            pt = ty_elab(tc, p->as.local.ty, TYOF_LOCAL);
        else if (p && p->ty)
            pt = p->ty;
        /* The variable is created through the body's Infer so that a
           parameter the expected type and the body both leave open is
           reported as the ambiguity it is (E311, type-inference.md 6.3).
           A bare ty_var is invisible to Infer's report_vars, which left the
           unconstrained variable in the closure type and made
           hir_verify_core abort on it (ISS-206). */
        else if (tc->infer)
            pt = infer_fresh(tc->infer, VK_GENERAL, p ? p->pos : e->pos,
                             false);
        pv[i] = pt;
        if (p)
            p->ty = pt;
    }
    if (fn && fn->n != n) {
        bad = true;
        (void)tc_err(tc, e->pos, E_300,
                     "closure has %u parameter(s) but the expected type takes %u",
                     (unsigned)n, (unsigned)fn->n);
    }

    /* Result: the expected one, else the written one, else the body's tail. */
    if (fn && fn->elem)
        ret = fn->elem;
    if (e->ret) {
        const Type *dr = ty_elab(tc, e->ret, TYOF_LOCAL);

        if (ret && !has_err(ret) && !has_err(dr) && dr != ret) {
            bool ok = tc->infer
                ? tc_unify(tc, ret, dr,
                           (InferOrigin){ e->pos, "closure result" })
                : ty_prune(ret)->shape == ty_prune(dr)->shape;

            if (!ok) {
                char a[192], b[192];

                ty_str_buf(tc->tctx, ty_prune(ret), a, sizeof a);
                ty_str_buf(tc->tctx, ty_prune(dr), b, sizeof b);
                bad = true;
                (void)tc_err(tc, e->pos, E_300,
                             "closure result '%s' does not match the expected '%s'",
                             b, a);
            }
        } else if (!ret) {
            ret = dr;
        }
    }

    /* The body runs in the closure's own frame: `return` answers to the
       closure result, and outer loop/defer state does not leak in. */
    ex0 = tc->expect;
    loop0 = tc->loop_depth;
    defer0 = tc->defer_depth;
    bex.ty = ret;
    bex.cx = CX_VALUE;
    tc->expect = ret ? &bex : NULL;
    tc->loop_depth = 0;
    tc->defer_depth = 0;
    tc_scope_push(tc);
    for (uint32_t i = 0; i < n; i++)
        tc_scope_bind(tc, e->params.v[i]);
    if (e->block)
        bodyt = check_block(tc, e->block, ret ? &bex : NULL);
    else
        (void)tc_err(tc, e->pos, E_399, "closure has no body");
    tc_scope_pop(tc);
    tc->expect = ex0;
    tc->loop_depth = loop0;
    tc->defer_depth = defer0;

    if (!e->block)
        bad = true;

    if (!ret && bodyt)
        ret = bodyt;
    if (!ret)
        ret = void_ty(tc);

    /* Capture analysis is C09's.  Without it an implicit list cannot be
       known; that gap is reported instead of being guessed. */
    cs = capture_analyze(tc, e);
    have_cs = true;
    if (!e->caps_written)
        record_caps(tc, e, &cs);

    if (!have_ctx) {
        if (e->caps_written)
            kind = written_kind(e->caps, e->ncaps);
        else if (have_cs && e->ncaps > 0)
            kind = capture_kind(&cs);
        else
            kind = CLK_PLAIN;
    }

    /* A capturing literal where a plain function pointer is expected (E016). */
    if (have_ctx && kind == CLK_PLAIN && e->ncaps > 0) {
        bad = true;
        (void)tc_err(tc, e->pos, E_016,
                     "a closure that captures is not a plain function pointer");
    }

    /* An explicit capture list: every entry is an outer place, its mode fits
       the kind (E014 in own/gc, E018 for `^x` in a shared closure), and the
       list names every outer place the body uses (E018). */
    if (e->caps_written) {
        for (uint32_t i = 0; i < e->ncaps; i++) {
            const HirCapture *c = &e->caps[i];

            if (!c->var) {
                bad = true;
                (void)tc_err(tc, c->pos, E_018,
                             "capture list names no outer variable");
            } else if ((kind == CLK_OWN || kind == CLK_GC) &&
                       (c->mode == HCAP_REF || c->mode == HCAP_MUT)) {
                bad = true;
                (void)tc_err(tc, c->pos, E_014,
                             "a borrow cannot be captured by an own or gc closure");
            } else if (kind == CLK_REF && c->mode == HCAP_MUT) {
                bad = true;
                (void)tc_err(tc, c->pos, E_018,
                             "an exclusive capture does not fit a shared closure");
            }
        }
        if (have_cs)
            for (size_t i = 0; i < cs.v.n; i++)
                if (!listed(e->caps, e->ncaps, cs.v.v[i].var)) {
                    bad = true;
                    (void)tc_err(tc, cs.v.v[i].pos, E_018,
                                 "capture list does not name an outer variable "
                                 "the body uses");
                    break;
                }
    }

    if (have_cs)
        capture_free(&cs);

    e->ty = bad ? ty_err(tc->tctx)
                : mk_closure_ty(tc, kind, pv, n, ret);
    return e->ty;
}
