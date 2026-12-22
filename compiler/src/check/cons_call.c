/* borrowck e11: call-site flow constraints
 * (spec/borrow-checker.md §10.6, Q76; compiler/docs/sir.md "Region
 * inference" item 4).
 *
 * Direct calls instantiate the callee signature with `sig_instantiate`
 * (fresh lifetime and type-argument slot variables): each argument's region
 * slots flow into its parameter slots, the result slots flow into the call
 * destination, and the callee's declared/implied bounds become `RS_BOUND`
 * constraints recorded in `RegionCx.cons`. The instantiated record is kept
 * in `RegionCx.calls`. Signature elision diagnostics are suppressed here:
 * elision is the borrow checker's and this pass must not emit final user diagnostics.
 *
 * Indirect calls (closures and function values): when the callee carries a
 * `SirSig` the same instantiation applies. Otherwise the function type is
 * read from the callee operand through the TyView, its function slots are
 * mapped onto the callee place's closure slots (after the outer borrow slot
 * for `ref`/`mut` closures), and arguments/result flow through them.
 *
 * Intrinsic calls carry no signature; the concurrency rows (`IN_TASK_START`,
 * `IN_SCOPE_ENTER`) get their region meaning in `cons_ret.c`. */

#include <stdlib.h>
#include <string.h>

#include "base.h"
#include "check/cons.h"
#include "check/intrin_rules.h"
#include "check/sigcache.h"
#include "sir/tyview.h"

/* Run sig_instantiate with a private diagnostic sink so the region pass
 * adds no user diagnostics; valid signatures are still cached in cx->sigs. */
static bool instantiate_quiet(ConsCtx *cc, const SirCallee *cal,
                              CallInst *ci) {
    CheckCx tmp;
    Diags *sink;
    bool own_map = false;
    bool ok;

    if (!cc || !cc->cx || !cal || !ci)
        return false;
    sink = diags_new(NULL);
    if (!sink)
        return false;
    tmp = *cc->cx;
    tmp.diags = sink;
    if (!tmp.sigs) {
        tmp.sigs = map_new_ptr();
        own_map = true;
    }
    ok = sig_instantiate(&tmp, cc->rcx, cal, ci);
    if (own_map)
        map_free(tmp.sigs);
    diags_free(sink);
    return ok;
}

static void apply_call(const ConsCtx *cc, const CallInst *ci,
                       const SirTerm *t, SirPt at) {
    uint32_t i;

    if (!cc || !cc->rcx || !ci || !t)
        return;
    for (i = 0; i < ci->nparam && i < t->u.call.nargs; i++) {
        ConsSlot *src = NULL;
        uint32_t nsrc;
        uint32_t off = ci->param_slot0 ? ci->param_slot0[i] : 0;
        uint32_t cnt = ci->param_nslots ? ci->param_nslots[i] : 0;

        if (!cnt || !ci->param_var)
            continue;
        nsrc = cons_operand_slots((ConsCtx *)cc, &t->u.call.args[i], &src);
        cons_flow_src_slots((ConsCtx *)cc, src, nsrc,
                            ci->param_var + off, cnt, at, RS_CALL);
        free(src);
    }
    if (ci->nret_slots && ci->ret_var) {
        ConsSlot *ds = NULL;
        uint32_t nd = cons_place_slots((ConsCtx *)cc, &t->u.call.dest, &ds);

        cons_flow_dst_slots((ConsCtx *)cc, ci->ret_var, ci->nret_slots,
                            ds, nd, at, RS_CALL);
        free(ds);
    }
    for (i = 0; i < ci->nbound; i++) {
        if (ci->bound_longer && ci->bound_shorter)
            cons_add(cc->rcx, ci->bound_longer[i], ci->bound_shorter[i], at,
                     RS_BOUND);
    }
    for (i = 0; i < ci->nimplied; i++) {
        if (ci->implied_longer && ci->implied_shorter)
            cons_add(cc->rcx, ci->implied_longer[i], ci->implied_shorter[i],
                     at, RS_BOUND);
    }
}

/* Type-based closure/function-value call. */
static void closure_call_type(ConsCtx *cc, const SirCallee *cal,
                              const SirTerm *t, SirPt at) {
    const SirBody *b = cc->body;
    const TyView *tv = b->tv;
    SirTy fty, fn_ty, ret_ty;
    SirTyKind fk;
    uint32_t fcnt = 0, offset = 0, nfn, nparams, i, cur = 0;
    uint32_t nps = 0;
    ConsSlot *fps = NULL;
    RVar *fvars;

    if (!tv || !tv->kind || !tv->nargs || !tv->arg)
        return;
    fty = ir_operand_type(b, &cal->fnval);
    if (!fty)
        fty = cal->fnval.ty;
    if (!fty)
        return;
    fk = tv->kind(tv->cx, fty);
    if (fk == STK_FN) {
        fn_ty = fty;
    } else if (fk == STK_CLOSURE_REF || fk == STK_CLOSURE_MUT ||
               fk == STK_CLOSURE_OWN || fk == STK_CLOSURE_GC) {
        fn_ty = tv->arg(tv->cx, fty, 0);
        if (fk == STK_CLOSURE_REF || fk == STK_CLOSURE_MUT)
            offset = 1u;
    } else {
        return;
    }
    if (!fn_ty || tv->kind(tv->cx, fn_ty) != STK_FN)
        return;
    nfn = tv->nargs(tv->cx, fn_ty);
    if (nfn < 1u)
        return;
    nparams = nfn - 1u;
    ret_ty = tv->arg(tv->cx, fn_ty, nfn - 1u);
    fcnt = cons_type_slot_count(tv, fn_ty);
    fvars = (RVar *)xcalloc(fcnt ? fcnt : 1u, sizeof *fvars);
    nps = cons_operand_slots(cc, &cal->fnval, &fps);
    for (i = 0; i < fcnt; i++) {
        RVar v = SIR_NONE;

        if (fps && offset + i < nps)
            v = fps[offset + i].var;
        if (v == SIR_NONE)
            v = cons_new_var(cc->rcx);
        fvars[i] = v;
    }
    free(fps);

    for (i = 0; i < nparams; i++) {
        SirTy pty = tv->arg(tv->cx, fn_ty, i);
        uint32_t pcnt = cons_type_slot_count(tv, pty);
        ConsSlot *as = NULL;
        uint32_t nas;

        if (cur + pcnt > fcnt)
            pcnt = fcnt - cur;
        if (pcnt == 0)
            continue;
        if (i < t->u.call.nargs) {
            nas = cons_operand_slots(cc, &t->u.call.args[i], &as);
            cons_flow_src_slots(cc, as, nas, fvars + cur, pcnt, at, RS_CALL);
            free(as);
        }
        cur += pcnt;
    }
    {
        uint32_t rcnt = cons_type_slot_count(tv, ret_ty);

        if (cur + rcnt > fcnt)
            rcnt = fcnt - cur;
        if (rcnt > 0) {
            ConsSlot *ds = NULL;
            uint32_t nd = cons_place_slots(cc, &t->u.call.dest, &ds);

            cons_flow_dst_slots(cc, fvars + cur, rcnt, ds, nd, at, RS_CALL);
            free(ds);
        }
    }
    free(fvars);
}

void cons_call_term(ConsCtx *cc, const SirTerm *t, SirPt at) {
    const SirCallee *cal;
    CallInst ci;

    if (!cc || !cc->body || !cc->rcx || !t || t->kind != TM_CALL)
        return;
    cal = &t->u.call.callee;
    if (cal->kind == CL_INTRINSIC)
        return;
    if (cal->kind == CL_FN || cal->sig) {
        if (instantiate_quiet(cc, cal, &ci)) {
            cons_push_call(cc->rcx, &ci);
            apply_call(cc, &ci, t, at);
            return;
        }
    }
    if (cal->kind == CL_INDIRECT)
        closure_call_type(cc, cal, t, at);
}
