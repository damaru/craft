#include "ct_int.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sema/sema.h"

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
