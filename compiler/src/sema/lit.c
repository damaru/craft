#include "sema/tc.h"

#include "base/codes.h"
#include "ct/ct.h"
#include "sema/sema.h"
#include "syntax/ast.h"

/* M3b B13: literal typing.  Integer and float literals become constrained
   inference variables and their range is checked after defaulting (E313);
   every other literal has a fixed type.  The sign of a negative literal is a
   unary minus node in HIR, so check_lit also recognises `-<literal>` and
   folds it into the range obligation.  Float literals are validated through
   M2's ct_fold_float (Q119, R2-8); no value is stored. */

static const Type *concrete(const Expect *ex) {
    return ex && ex->ty ? ty_prune(ex->ty) : NULL;
}

static bool int_lit_type(const Type *t) {
    return t && t->kind == TY_PRIM && ty_is_int(t);
}

static bool float_lit_type(const Type *t) {
    return t && t->kind == TY_PRIM && ty_is_float(t);
}

static const Type *lit_int(Tc *tc, HirExpr *e, const Expect *ex, uint64_t mag, bool neg) {
    const Type *et = concrete(ex);
    const Type *t = NULL;
    const TargetCfg *cfg = (tc && tc->sema) ? tc->sema->opts.tcfg : NULL;

    if (e->lit.u.i.overflow) {
        /* SY-H1: the lexer saturates such a literal to UINT64_MAX, so `mag`
           is not the value written and printing it would name the wrong
           number; say what is actually wrong instead. */
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_313,
                      "integer literal is out of range for every integer type "
                      "(it does not fit in 64 bits)");
    }
    if (int_lit_type(et))
        t = et;
    if (!t) {
        if (tc->infer) {
            t = infer_fresh(tc->infer, VK_INT, e->pos, false);
        } else {
            t = ty_prim(tc->tctx, P_I32);
            if (!prim_fits_tcfg(t->prim, neg, mag, cfg)) {
                e->ty = ty_err(tc->tctx);
                return tc_err(tc, e->pos, E_313,
                              "integer literal %s%llu is out of range for type 'i32'",
                              neg ? "-" : "", (unsigned long long)mag);
            }
        }
    }
    if (tc->infer) {
        Oblig o = { 0 };

        o.k = OB_INT_RANGE;
        o.at = e->pos;
        o.a = t;
        o.mag = mag;
        o.neg = neg;
        o.node = e;
        o.cfg = cfg;
        infer_defer(tc->infer, &o);
    } else if (t->kind == TY_PRIM && ty_is_int(t) &&
               !prim_fits_tcfg(t->prim, neg, mag, cfg)) {
        char ts[64];

        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_313,
                      "integer literal %s%llu is out of range for type '%s'",
                      neg ? "-" : "", (unsigned long long)mag, ts);
    }
    e->ty = t;
    return t;
}

static const Type *lit_float(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *et = concrete(ex);
    const Type *t;
    int bits = 64;

    if (float_lit_type(et)) {
        t = et;
        bits = et->prim == P_F32 ? 32 : 64;
    } else if (tc->infer) {
        t = infer_fresh(tc->infer, VK_FLOAT, e->pos, false);
    } else {
        t = ty_prim(tc->tctx, P_F64);
    }
    if (tc->sema) {
        uint64_t bits_out;

        if (ct_fold_float(tc->sema, e, bits, &bits_out) != 0) {
            e->ty = ty_err(tc->tctx);
            return e->ty;
        }
    }
    e->ty = t;
    return t;
}

static const Type *lit_null(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t = concrete(ex);

    /* §4.2: null has type ptr(T) for any T.  A function pointer is a plain C
       pointer of a function type (§4.6: "A function pointer is a plain C
       function pointer of a function type, with no environment"), so an
       expected function type is a null pointer of that type as well;
       ISS-171: `var f: (i32) -> i32 = null;` was E311 even though the
       annotation named the type.  Closure types are structs (§4.6, Q123)
       and every other expected type still leaves null with no pointer type
       to infer: E311. */
    if (t && (t->kind == TY_PTR || t->kind == TY_FN)) {
        e->ty = t;
        return t;
    }
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_311,
                  "cannot infer the pointer type of null; add a type annotation");
}

const Type *check_lit(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *t;

    if (!e)
        return NULL;
    switch (e->kind) {
    case HX_INT:
        return lit_int(tc, e, ex, e->lit.u.i.mag, false);
    case HX_FLOAT:
        return lit_float(tc, e, ex);
    case HX_CHAR:
        t = ty_prim(tc->tctx, P_CHAR);
        break;
    case HX_BOOL:
        t = ty_prim(tc->tctx, P_BOOL);
        break;
    case HX_STR:
        t = ty_str(tc->tctx, region_static(tc->tctx));
        break;
    case HX_DURATION:
        t = ty_prim(tc->tctx, P_U64);
        break;
    case HX_NULL:
        return lit_null(tc, e, ex);
    case HX_UNARY:
        if (e->op != UN_NEG || !e->a)
            return NULL;
        if (e->a->kind == HX_INT) {
            t = lit_int(tc, e->a, ex, e->a->lit.u.i.mag, true);
            e->ty = t;
            return t;
        }
        if (e->a->kind == HX_FLOAT) {
            t = lit_float(tc, e, ex);
            e->a->ty = t;
            return t;
        }
        return NULL;
    default:
        return NULL;
    }
    e->ty = t;
    return t;
}
