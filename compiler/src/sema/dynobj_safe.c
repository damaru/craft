#include "sema/dynobj.h"

/* generics C02: object safety of a requirement used in a trait object
   (generics.md §5, Q135, Q154; Requirement 24).

   A requirement `R(T)` is object safe iff, in every operation:

     - the requirement has exactly one type parameter T (a second type
       parameter, or none at all, cannot be the single erased payload);
     - the operation has no type or const parameters of its own
       (`OBJ_OWN_PARAMS`) and no requirement constraint of its own
       (`OBJ_OWN_CONSTRAINT`); lifetime parameters, and where clauses that
       relate only lifetimes, are allowed because lifetimes are erased (Q154);
     - T appears only as the receiver (`self: ref(T)`, `self: mut(T)` or
       `self: own(T)`): the first value parameter is that receiver, no other
       parameter and no result mentions T (`OBJ_T_NOT_RECEIVER`).

   The requirement's own lifetime and const parameters are not T's: lifetime
   parameters are exempt, and a const parameter is rejected as an own
   parameter of the requirement (a trait object cannot carry a const
   argument). `bad_op` is the index of the first failing operation (0 for a
   failure of the requirement as a whole). The caller reports E505; this
   function only classifies. */

static bool mentions_param(const Type *t, Decl owner, uint32_t idx, int depth) {
    uint32_t i;

    t = ty_prune(t);
    if (!t || depth > 32)
        return false;
    if (t->kind == TY_PARAM)
        return t->decl == owner && t->idx == idx;
    switch (t->kind) {
    case TY_PTR: case TY_CONST: case TY_OWN: case TY_GC: case TY_REF: case TY_MUT:
    case TY_SLICE: case TY_SLICE_MUT: case TY_ARRAY: case TY_VEC:
        return mentions_param(t->elem, owner, idx, depth + 1);
    case TY_FN:
        for (i = 0; i < t->n; i++)
            if (t->kids && mentions_param(t->kids[i], owner, idx, depth + 1))
                return true;
        return mentions_param(t->elem, owner, idx, depth + 1);
    case TY_TUPLE: case TY_ADT: case TY_DYN:
        for (i = 0; i < t->n; i++)
            if (t->kids && mentions_param(t->kids[i], owner, idx, depth + 1))
                return true;
        return false;
    default:
        return false;
    }
}

/* The receiver is `ref(T)` / `mut(T)` / `own(T)` according to `self`. */
static bool receiver_ok(const Type *t, SelfMode self, Decl owner, uint32_t idx) {
    uint8_t want;

    t = ty_prune(t);
    if (!t)
        return false;
    switch (self) {
    case SELF_REF: want = TY_REF; break;
    case SELF_MUT: want = TY_MUT; break;
    case SELF_OWN: want = TY_OWN; break;
    default: return false;             /* no receiver, or `self: T` by value */
    }
    if (t->kind != want || !t->elem)
        return false;
    return ty_prune(t->elem)->kind == TY_PARAM &&
           ty_prune(t->elem)->decl == owner && ty_prune(t->elem)->idx == idx;
}

bool dyn_object_safe(GenCtx *g, ReqId r, uint32_t *bad_op, ObjWhy *why) {
    const Req *q = g ? req_get(g, r) : NULL;
    uint32_t ntype = 0, nconst = 0, tidx = 0, i;
    bool found_t = false;

    if (bad_op)
        *bad_op = 0;
    if (why)
        *why = OBJ_OK;
    if (!g || !q)
        return false;
    for (i = 0; i < q->gen.nparams; i++) {
        const GParam *p = &q->gen.params[i];

        if (p->kind == GP_TYPE) {
            if (!found_t) {
                found_t = true;
                tidx = i;
            }
            ntype++;
        } else if (p->kind == GP_CONST) {
            nconst++;
        }
    }
    if (ntype != 1) {
        if (why)
            *why = OBJ_MULTI_PARAM_REQ;
        return false;
    }
    if (nconst) {
        /* A const parameter of the requirement is an own `const` parameter
           the erased object cannot supply. It is a failure of the
           requirement itself, not of an operation (MC-5 names it so). */
        if (why)
            *why = OBJ_REQ_CONST_PARAM;
        return false;
    }
    for (i = 0; i < q->nops; i++) {
        const ReqOp *op = &q->ops[i];
        const Type *sig = op ? op->sig : NULL;
        uint32_t k;

        if (!op)
            continue;
        /* The operation's own type/const parameters (its lifetime parameters
           are allowed and do not appear here). */
        if (op->gen.nparams) {
            for (k = op->gen.nhead; k < op->gen.nparams; k++) {
                GParamKind kind = op->gen.params[k].kind;

                if (kind == GP_TYPE || kind == GP_CONST) {
                    if (bad_op)
                        *bad_op = i;
                    if (why)
                        *why = OBJ_OWN_PARAMS;
                    return false;
                }
            }
        }
        if (op->gen.nwhere > 0) {
            if (bad_op)
                *bad_op = i;
            if (why)
                *why = OBJ_OWN_CONSTRAINT;
            return false;
        }
        if (!sig || sig->kind != TY_FN) {
            if (bad_op)
                *bad_op = i;
            if (why)
                *why = OBJ_T_NOT_RECEIVER;
            return false;
        }
        /* Receiver: the first value parameter. */
        if (!sig->n || !sig->kids || !receiver_ok(sig->kids[0], op->self, q->def, tidx)) {
            if (bad_op)
                *bad_op = i;
            if (why)
                *why = OBJ_T_NOT_RECEIVER;
            return false;
        }
        /* No other parameter and no result may mention T. */
        for (k = 1; k < sig->n; k++)
            if (sig->kids && mentions_param(sig->kids[k], q->def, tidx, 0)) {
                if (bad_op)
                    *bad_op = i;
                if (why)
                    *why = OBJ_T_NOT_RECEIVER;
                return false;
            }
        if (mentions_param(sig->elem, q->def, tidx, 0)) {
            if (bad_op)
                *bad_op = i;
            if (why)
                *why = OBJ_T_NOT_RECEIVER;
            return false;
        }
    }
    return true;
}

bool dyn_consumes(DynKind m, SelfMode op) {
    return m == DYN_OWN && op == SELF_OWN;
}
