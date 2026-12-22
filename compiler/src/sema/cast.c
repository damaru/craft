#include "sema/tc.h"
#include "sema/tc_chain.h"

#include "base/codes.h"
#include "dyn_check.h"
#include "sema/sema.h"
#include "sema/traits.h"
#include "sema/hir_core.h"
#include "syntax/ast.h"

/* M3b B17: `e as T` (language.md §4.8).  cast_class owns the table; this file
   turns its answer into a type, rejects the unlisted rows with E314, records
   F2_NEEDS_UNSAFE for the rows §4.8 and §12.3 put behind `unsafe` (read by
   check_expr's one gate, ISS-200), and checks that an enum-to-integer cast
   can hold every discriminant (Q200). */

static const Type *cast_err(Tc *tc, HirExpr *e, const char *fmt,
                            const Type *from, const Type *to) {
    char fs[192], ts[192];

    if (from)
        ty_str_buf(tc->tctx, from, fs, sizeof fs);
    else
        fs[0] = '\0';
    if (to)
        ty_str_buf(tc->tctx, to, ts, sizeof ts);
    else
        ts[0] = '\0';
    e->ty = ty_err(tc->tctx);
    return tc_err(tc, e->pos, E_314, fmt, fs, ts);
}

static bool enum_discs_fit(Tc *tc, const Type *enum_ty, PrimKind pk) {
    const HirDef *en = enum_ty->decl;
    const Type *under;
    bool sgn = false, inferred;

    if (!en || en->kind != DK_ENUM)
        return true;
    under = en->as.en.underlying ? ty_prune(en->as.en.underlying->ty) : NULL;
    if (under && under->kind == TY_PRIM)
        sgn = prim_is_signed((PrimKind)under->prim);
    /* Q200 / ISS-207: without `: T` the discriminant's own sign is the
       enum's.  The emission of such an enum already reads a pattern whose
       sign bit is set as a written negative constant (`A = -1`), so a cast
       to a signed target must see it as negative here too instead of
       treating every pattern as an unsigned magnitude. */
    inferred = under == NULL;
    for (uint32_t i = 0; i < en->as.en.variants.n; i++) {
        uint64_t bits, mag;
        bool neg;

        if (!enum_disc_of(tc, enum_ty, i, &bits))
            continue;
        neg = (sgn || inferred) && (int64_t)bits < 0;
        mag = neg ? (uint64_t)0 - bits : bits;
        if (!prim_fits_tcfg(pk, neg, mag,
                            tc->sema ? tc->sema->opts.tcfg : NULL))
            return false;
    }
    return true;
}

/* ISS-170: a cast operand that is still an unconstrained literal variable
   (`1 as i32`, `0 as u64`, `1.5 as f32`) has no type for cast_class to read,
   so every literal cast was E314 `cannot cast '?0'`.  The cast's target is
   not the operand's expected type: `as` converts the operand's own value,
   and spec/language.md §5 fixes that type without context ("Without a type
   from context, an integer literal is i32", a float literal is f64) and
   keeps the range rule for it ("After inference (including the default
   i32), the literal's value must be representable in its type").  So bind
   the literal variable to its default here, before the cast is classified;
   the deferred INT_RANGE obligation still checks the value against that
   type, so `0xFFFF_FFFF as i32` stays E313 while `0 as u64` is i32 as u64.
   Picking the smallest integer type that holds the value instead would turn
   `0xFFFF_FFFF as i32` into a u32->i32 wrap, which §5 says is an error, and
   taking the cast target as the expectation would break the rows whose
   target is not a numeric type (`1 as char`, `0 as ptr i32`, `1.5 as i32`). */
static const Type *default_lit_operand(Tc *tc, const Type *from, Pos at) {
    from = ty_prune(from);
    if (!tc->infer || !from || from->kind != TY_VAR || !from->var ||
        (from->flags & TF_HAS_ERR))
        return from;
    if (from->var->vk == VK_INT)
        (void)tc_unify(tc, from, ty_prim(tc->tctx, P_I32),
                       (InferOrigin){ at, "cast operand" });
    else if (from->var->vk == VK_FLOAT)
        (void)tc_unify(tc, from, ty_prim(tc->tctx, P_F64),
                       (InferOrigin){ at, "cast operand" });
    return ty_prune(from);
}

/* Bind every still-free inference variable in `t` to the error type.  The
   cast already carries its own diagnostic (E300/E311) for a target hole, so
   leaving the variable free would make infer_finish's report_vars add a
   second E311 at the hole for the same mistake. */
static void poison_vars(Tc *tc, const Type *t) {
    t = ty_prune(t);
    if (!t)
        return;
    if (t->kind == TY_VAR) {
        if (t->var && !t->var->bound)
            t->var->bound = ty_err(tc->tctx);
        return;
    }
    if (!(t->flags & TF_HAS_VAR))
        return;
    if (t->elem)
        poison_vars(tc, t->elem);
    for (uint32_t i = 0; t->kids && i < t->n; i++)
        poison_vars(tc, t->kids[i]);
}

static bool int_lit_val(const HirExpr *e, bool *neg, uint64_t *mag) {
    if (!e)
        return false;
    if (e->kind == HX_INT && !e->lit.u.i.overflow) {
        *neg = false;
        *mag = e->lit.u.i.mag;
        return true;
    }
    if (e->kind == HX_UNARY && e->op == UN_NEG && e->a &&
        e->a->kind == HX_INT && !e->a->lit.u.i.overflow) {
        *neg = true;
        *mag = e->a->lit.u.i.mag;
        return true;
    }
    return false;
}

const Type *check_cast(Tc *tc, HirExpr *e, const Expect *ex) {
    const Type *from, *to;
    enum CastClass cls;
    bool lit_neg = false;
    uint64_t lit_mag = 0;

    if (!e)
        return NULL;
    if (!e->tyarg) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399, "cast without a target type");
    }

    if (int_lit_val(e->a, &lit_neg, &lit_mag)) {
        /* Widening cast of an integer literal (e.g. 0xffffffff as c_ulong,
           9223372036854775807 as c_longlong): when the target integer type
           can represent the literal value directly, type the literal at that
           target rather than defaulting it to i32 first.  Narrowing or
           same-type out-of-range casts (e.g. 0xFFFF_FFFF as i32) and sign
           changes (e.g. -1 as u32) keep the default i32 rule so E313 and
           explicit wrapping conversions stay unchanged. */
        to = ty_elab(tc, e->tyarg, TYOF_LOCAL);
        if (to && to->kind == TY_PRIM && ty_is_int(to) &&
            prim_fits_tcfg((PrimKind)to->prim, lit_neg, lit_mag,
                           tc->sema ? tc->sema->opts.tcfg : NULL)) {
            Expect lit_ex = { to, CX_VALUE };

            from = check_expr(tc, e->a, &lit_ex);
        } else {
            from = check_expr(tc, e->a, NULL);
        }
    } else if (e->a && e->a->kind == HX_NULL) {
        /* `null as ptr(T)` / `null as (A) -> R`: an explicit null cast names
           the pointer or function-pointer type for the null constant. */
        to = ty_elab(tc, e->tyarg, TYOF_LOCAL);
        if (to && (to->kind == TY_PTR || to->kind == TY_FN)) {
            Expect null_ex = { to, CX_VALUE };

            from = check_expr(tc, e->a, &null_ex);
        } else {
            from = check_expr(tc, e->a, NULL);
        }
    } else {
        from = check_expr(tc, e->a, NULL);
        to = ty_elab(tc, e->tyarg, TYOF_LOCAL);
    }
    if (!from || !to) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_399,
                      "cast without an operand or target type");
    }

    from = default_lit_operand(tc, from, e->a->pos);
    if (from && from->kind == TY_VAR && from->var && !from->var->bound) {
        e->ty = ty_err(tc->tctx);
        return tc_err(tc, e->pos, E_311,
                      "cannot infer the operand type of a cast; add a type annotation");
    }
    to = ty_prune(to);
    if (from->kind == TY_ERR || (from->flags & TF_HAS_ERR) ||
        to->kind == TY_ERR || (to->flags & TF_HAS_ERR)) {
        poison_vars(tc, to);
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    /* A hole in the cast's target (`x as ptr _`) is filled from the expected
       type, as a hole in a binding annotation is, and the cast node keeps
       the unified type so the enclosing coercion resolves it.  With nothing
       to fill it the target would stay non-ground and hir_verify_core would
       abort the compiler (`1 as ptr _`); report E311 instead. */
    if (to->flags & TF_HAS_VAR) {
        const Type *et = ex && ex->ty ? ty_prune(ex->ty) : NULL;

        if (et && !(et->flags & TF_HAS_ERR) && tc->infer &&
            !tc_unify(tc, to, et,
                      (InferOrigin){ e->pos, "cast target" })) {
            poison_vars(tc, to);
            e->ty = ty_err(tc->tctx);
            return e->ty;
        }
        /* TF_HAS_VAR is a structural flag fixed when the type was built, so
           re-zonk to see whether the unification filled the hole. */
        to = ty_zonk(tc->tctx, to);
        if (to->flags & TF_HAS_VAR) {
            poison_vars(tc, to);
            e->ty = ty_err(tc->tctx);
            return tc_err(tc, e->pos, E_311,
                          "cannot infer the cast target type; add a type "
                          "annotation");
        }
    }

    /* M4d MD-2: an explicit trait-object coercion `&x as dyn_ref(a, R)` /
       `^x as dyn_mut(a, R)` / value as `dyn_own(R)` (generics.md §5). */
    if (to->kind == TY_DYN) {
        unsigned rc = tc_dyn_cast(tc, e, from, to);

        if (rc != 0) {
            if (!e->ty)
                e->ty = ty_err(tc->tctx);
            return e->ty;
        }
        e->ty = to;
        return to;
    }

    cls = cast_class(tc->tctx, from, to);
    if (cls == CAST_NONE)
        return cast_err(tc, e, "cannot cast '%s' to '%s'", from, to);
    if (cls == CAST_ENUM_INT && !enum_discs_fit(tc, from, (PrimKind)to->prim))
        return cast_err(tc, e,
                        "cannot cast '%s' to '%s': the target cannot hold "
                        "every discriminant", from, to);
    /* §4.8, §12.3: the conversions cast_class classes as CAST_UNSAFE require
       `unsafe`, except the address-to-pointer cast (`&x as ptr T`, `^x as
       ptr T`), which the language uses as the ordinary way to take a raw
       pointer to a place and which stays safe (ISS-180).  The unsafe rows
       record the operation; check_expr's one gate reports E400 outside
       `unsafe` (ISS-200). */
    if (cls == CAST_UNSAFE &&
        !(to->kind == TY_PTR &&
          (from->kind == TY_REF || from->kind == TY_MUT)))
        e->flags2 |= F2_NEEDS_UNSAFE;

    e->ty = to;
    return to;
}
