#include "ct_int.h"

#include "sema/sema.h"

int ct_call_body(CtCtx *cx, HirDef *fn, const CtVal *const *args, uint32_t n, Pos call,
                 const CtVal **out) {
    uint32_t mark = ct_bind_mark(cx);
    HirDef *saved_fn = cx->fn;
    bool saved_ret = cx->returned;
    int rc = 0;

    if (!fn) {
        *out = NULL;
        return 0;
    }
    if (ct_frame_push(cx, fn, call))
        return 1;
    cx->returned = false;
    cx->ret = NULL;
    for (uint32_t i = 0; i < fn->as.fn.params.n && i < n; i++)
        ct_bind(cx, fn->as.fn.params.v[i], args[i]);
    if (fn->as.fn.body)
        rc = ct_eval_block_ct(cx, fn->as.fn.body);
    if (rc == 0) {
        const CtVal *tail = NULL;

        if (cx->returned)
            tail = cx->ret;
        else if (fn->as.fn.body && fn->as.fn.body->tail) {
            if (ct_eval_expr_ct(cx, fn->as.fn.body->tail, &tail))
                rc = 1;
        }
        *out = tail;
    }
    cx->returned = saved_ret;
    cx->fn = saved_fn;
    ct_frame_pop(cx);
    ct_bind_release(cx, mark);
    return rc;
}
