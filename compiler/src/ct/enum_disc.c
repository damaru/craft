#include "ct_int.h"

#include <string.h>

#include "sema/sema.h"

static int width_of(Sema *s, const HirTy *underlying, int *bits, bool *sgn) {
    const char *n;

    *bits = 32;
    *sgn = true;
    if (!underlying || !underlying->def)
        return 0;
    n = intern_str(s->in, underlying->def->name, NULL);
    if (strcmp(n, "i8") == 0) *bits = 8;
    else if (strcmp(n, "i16") == 0) *bits = 16;
    else if (strcmp(n, "i32") == 0) *bits = 32;
    else if (strcmp(n, "i64") == 0) *bits = 64;
    else if (strcmp(n, "u8") == 0) { *bits = 8; *sgn = false; }
    else if (strcmp(n, "u16") == 0) { *bits = 16; *sgn = false; }
    else if (strcmp(n, "u32") == 0) { *bits = 32; *sgn = false; }
    else if (strcmp(n, "u64") == 0) { *bits = 64; *sgn = false; }
    else if (strcmp(n, "usize") == 0) { *bits = 64; *sgn = false; }
    else if (strcmp(n, "c_int") == 0) { *bits = 32; }
    return 0;
}

int enum_discs(Sema *s, HirDef *en) {
    int bits;
    bool sgn;
    uint64_t next = 0;

    if (!en || en->kind != DK_ENUM)
        return 0;
    width_of(s, en->as.en.underlying, &bits, &sgn);
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        HirDef *v = en->as.en.variants.v[i];

        if (v->as.variant.value) {
            CtCtx *cx = ct_ctx_new(s, en->unit, en->unit ? en->unit->scope : NULL, UINT32_MAX);
            const CtVal *val = NULL;

            if (ct_eval_expr_ct(cx, v->as.variant.value, &val) == 0 && val && val->k == CV_INT) {
                next = (uint64_t)val->as.i;
            } else {
                sema_diag(s, SEV_ERROR, 601, v->pos, 0,
                          "a variant value must be an integer constant");
                return 1;
            }
        }
        v->as.variant.disc = next;
        v->as.variant.has_disc = true;
        v->as.variant.tag = i;
        next++;
    }
    (void)bits;
    (void)sgn;
    return 0;
}
