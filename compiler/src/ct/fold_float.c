#include "ct.h"
#include "ct_int.h"
#include "value.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sema/sema.h"

static int float_ty_bits(Sema *s, const HirTy *t) {
    const HirDef *td;
    const char *n;

    if (!s || !t || t->kind != HT_NAME || !t->def)
        return 0;
    td = t->def;
    while (td && td->kind == DK_ALIAS && td->as.alias.head)
        td = td->as.alias.head;
    if (!td || td->kind != DK_PRIM)
        return 0;
    n = intern_str(s->in, td->name, NULL);
    if (!n)
        return 0;
    if (strcmp(n, "f32") == 0)
        return 32;
    if (strcmp(n, "f64") == 0)
        return 64;
    return 0;
}

static int fold(Sema *s, const HirExpr *e, int bits, double *out) {
    if (!e)
        return 1;
    switch (e->kind) {
    case HX_FLOAT: {
        char *end = NULL;
        double v = strtod(e->lit.u.f.text ? e->lit.u.f.text : "", &end);

        if (!end || (end && *end)) {
            sema_diag(s, SEV_ERROR, 603, e->pos, 0, "a float in compile-time code");
            return 1;
        }
        *out = bits == 32 ? (double)(float)v : v;
        return 0;
    }
    case HX_DEF:
    case HX_QUAL:
        if (e->def && e->def->kind == DK_CONST &&
            float_ty_bits(s, e->def->as.cnst.ty) != 0 &&
            e->def->state != DS_EVALUATING) {
            return fold(s, e->def->as.cnst.init, bits, out);
        }
        sema_diag(s, SEV_ERROR, 603, e->pos, 0, "a float in compile-time code");
        return 1;
    case HX_CAST: {
        int tbits = float_ty_bits(s, e->tyarg);

        if (tbits != 0 && e->a) {
            if (e->a->kind == HX_FLOAT || e->a->kind == HX_CAST ||
                (e->a->kind == HX_UNARY && e->a->op == UN_NEG) ||
                e->a->kind == HX_BINARY ||
                ((e->a->kind == HX_DEF || e->a->kind == HX_QUAL) &&
                 e->a->def && e->a->def->kind == DK_CONST &&
                 float_ty_bits(s, e->a->def->as.cnst.ty) != 0)) {
                double a;

                if (fold(s, e->a, tbits, &a) == 0) {
                    *out = bits == 32 ? (double)(float)a : a;
                    return 0;
                }
                return 1;
            }
            {
                CtCtx *cx = ct_ctx_new(s, NULL, NULL, UINT32_MAX);
                const CtVal *v = NULL;
                int rc = ct_eval_expr_ct(cx, e->a, &v);

                if (rc == 0 && v && v->k == CV_INT) {
                    double dv = v->sgn ? (double)v->as.i : (double)v->as.u;

                    *out = (bits == 32 || tbits == 32) ? (double)(float)dv : dv;
                    ct_ctx_free(cx);
                    return 0;
                }
                ct_ctx_free(cx);
            }
        }
        sema_diag(s, SEV_ERROR, 603, e->pos, 0, "a float in compile-time code");
        return 1;
    }
    case HX_BINARY: {
        double a, b;

        if (fold(s, e->a, bits, &a) || fold(s, e->b, bits, &b))
            return 1;
        switch (e->op) {
        case BIN_ADD: *out = a + b; break;
        case BIN_SUB: *out = a - b; break;
        case BIN_MUL: *out = a * b; break;
        case BIN_DIV: *out = a / b; break;
        default:
            sema_diag(s, SEV_ERROR, 603, e->pos, 0, "this operator is not allowed on floats in compile-time code");
            return 1;
        }
        if (bits == 32)
            *out = (double)(float)*out;
        return 0;
    }
    case HX_UNARY:
        if (e->op == UN_NEG) {
            double a;

            if (fold(s, e->a, bits, &a))
                return 1;
            *out = -a;
            return 0;
        }
        sema_diag(s, SEV_ERROR, 603, e->pos, 0, "this operator is not allowed on floats in compile-time code");
        return 1;
    default:
        sema_diag(s, SEV_ERROR, 603, e->pos, 0, "a float in compile-time code");
        return 1;
    }
}

int ct_fold_float(Sema *s, const HirExpr *e, int bits, uint64_t *out) {
    double v;

    if (bits != 32 && bits != 64)
        return 1;
    if (fold(s, e, bits, &v))
        return 1;
    if (bits == 32) {
        float f = (float)v;
        uint32_t u;

        memcpy(&u, &f, sizeof u);
        *out = u;
    } else {
        uint64_t u;

        memcpy(&u, &v, sizeof u);
        *out = u;
    }
    return 0;
}
