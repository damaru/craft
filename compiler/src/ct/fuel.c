#include "ct_int.h"

#include <stdarg.h>
#include <stdio.h>

#include "sema/sema.h"

int ct_step(CtCtx *cx, Pos at) {
    if (cx->trapping)
        return 1;
    cx->steps++;
    if (cx->budget && cx->steps > cx->budget) {
        sema_diag(cx->sema, SEV_ERROR, 600, at, 0,
                  "compile-time fuel exhausted after %llu steps (budget %llu)",
                  (unsigned long long)cx->steps, (unsigned long long)cx->budget);
        cx->trapping = true;
        return 1;
    }
    return 0;
}

int ct_frame_push(CtCtx *cx, HirDef *fn, Pos call, const Node *call_node) {
    if (cx->nframes == cx->capframes) {
        uint32_t cap = cx->capframes ? cx->capframes * 2 : 16;
        struct CtFrame *v = arena_alloc(cx->sema->arena, cap * sizeof *v);

        if (cx->nframes)
            for (uint32_t i = 0; i < cx->nframes; i++)
                v[i] = cx->frames[i];
        cx->frames = v;
        cx->capframes = cap;
    }
    if (cx->nframes >= cx->max_depth) {
        sema_diag(cx->sema, SEV_ERROR, 600, call, 0, "call depth %u exceeds the limit of %u",
                  cx->nframes + 1, cx->max_depth);
        cx->trapping = true;
        return 1;
    }
    cx->frames[cx->nframes].fn = fn;
    cx->frames[cx->nframes].call = call;
    cx->frames[cx->nframes].call_node = call_node;
    cx->nframes++;
    return 0;
}

void ct_frame_pop(CtCtx *cx) {
    if (cx->nframes)
        cx->nframes--;
}

