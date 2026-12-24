#include "ct_int.h"
#include <string.h>

#include "base/intern.h"
#include "sema/hir_core.h"
#include "sema/sema.h"
#include "sema/resolve.h"

/* interp_expr.c, the interpreter's entry point for an expression whose
 * position has a known type: a `const`'s declared type is the expectation its
 * initialiser is read with, so a literal in it takes that primitive type
 * (CT-H4). Declared here rather than in ct_int.h on purpose: nothing outside
 * the interpreter evaluates a body expression. */
int ct_eval_expr_want(CtCtx *, const HirExpr *, const HirTy *, const CtVal **);
/* expand_call.c: the steps the current expansion tree has spent. Compile-time
 * work a build-time expansion did is otherwise invisible to g_steps, and it is
 * the common case -- a `const` whose initialiser is a `comptime fn` call is folded
 * before ct_eval_const ever sees it, so the driver's evaluation spends one
 * step on the folded node. `--stats` therefore reports both counters.
 * Declared here rather than in ct_int.h because that header is frozen for
 * this batch. */
uint64_t ct_expand_steps_total(void);

/* a float constant expression (Q119, language.md §3.2) is folded by
   ct_fold_float, not by the interpreter, and may initialize a top-level
   `const`/`var` of type f32 or f64. The declared type is read from the
   written HirTy (following an alias to its head), the same way the
   interpreter reads primitive expectations. Returns the width in bits
   (32/64), or 0 when the declaration is not a float primitive. */
int ct_const_float_bits(Sema *s, const HirDef *d) {
    const HirTy *t;
    const HirDef *td;
    const char *n;

    if (!s || !d || d->kind != DK_CONST)
        return 0;
    t = d->as.cnst.ty;
    if (!t || t->kind != HT_NAME || !t->def)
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

/* Validate and fold a const whose declared type is f32/f64. There is no
   CtVal for a float (Q46: floats are outside the compile-time value subset),
   so the success leaves `cval` NULL and records DS_VALUE_DONE; the emitter
   lowers the expression itself, which keeps its C constant-expression
   spelling. A float reaching the interpreter is still E603: eval_const_def
   refuses a float const with no cval. */
static int eval_float_const(Sema *s, HirDef *cnst, const CtVal **out) {
    int bits = ct_const_float_bits(s, cnst);
    uint64_t ieee = 0;

    *out = NULL;
    if (cnst->state == DS_VALUE_DONE)
        return 0;
    if (ct_fold_float(s, cnst->as.cnst.init, bits, &ieee) != 0) {
        cnst->state = DS_ERROR;
        return 1;
    }
    cnst->state = DS_VALUE_DONE;
    return 0;
}

static bool static_const_ty_agg(const HirTy *t) {
    const HirDef *td;

    if (!t)
        return false;
    if (t->kind == HT_ARRAY || t->kind == HT_TUPLE)
        return true;
    if (t->kind == HT_NAME && t->def) {
        td = t->def;
        while (td && td->kind == DK_ALIAS && td->as.alias.head)
            td = td->as.alias.head;
        if (td && (td->kind == DK_STRUCT || td->kind == DK_UNION))
            return true;
    }
    return false;
}

static bool static_const_lvalue(const HirExpr *e, bool *has_special) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_DEF:
    case HX_QUAL:
        if (!e->def)
            return false;
        if (e->def->kind == DK_CONST || e->def->kind == DK_VAR ||
            e->def->kind == DK_FN) {
            *has_special = true;
            return true;
        }
        return false;
    case HX_INDEX:
        return static_const_lvalue(e->a, has_special) && e->b != NULL;
    case HX_MEMBER:
        return static_const_lvalue(e->a, has_special);
    default:
        return false;
    }
}

/* Check whether a top-level `const` initializer is a valid C99 static
 * constant expression containing forms that have no CtVal representation
 * (float fields in aggregates, `null` pointers/elements, address-of static
 * items, and function pointers/tables). Pure integer/bool/char/str/array
 * constants leave *has_special false so they keep going through the CT
 * interpreter and produce a full CtVal. */
static bool static_const_check(Sema *s, const HirExpr *e, bool allow_float,
                               bool *has_special, int depth) {
    if (!e || depth > 16)
        return false;
    switch (e->kind) {
    case HX_INT:
    case HX_CHAR:
    case HX_BOOL:
    case HX_STR:
    case HX_DURATION:
        return true;
    case HX_FLOAT:
        if (!allow_float)
            return false;
        *has_special = true;
        return true;
    case HX_NULL:
        *has_special = true;
        return true;
    case HX_DEF:
    case HX_QUAL:
        if (!e->def)
            return false;
        if (e->def->kind == DK_FN) {
            *has_special = true;
            return true;
        }
        if (e->def->kind == DK_CONST) {
            if (e->def->as.cnst.cval)
                return true;
            if (e->def->state == DS_VALUE_DONE) {
                *has_special = true;
                return true;
            }
            if (ct_const_float_bits(s, e->def) != 0) {
                if (!allow_float)
                    return false;
                *has_special = true;
                return true;
            }
            return e->def->state != DS_EVALUATING &&
                   e->def->as.cnst.init != NULL &&
                   static_const_check(s, e->def->as.cnst.init, allow_float,
                                      has_special, depth + 1);
        }
        return false;
    case HX_UNARY:
        if (e->op == UN_ADDR || e->op == UN_MUTADDR)
            return static_const_lvalue(e->a, has_special);
        if (e->op == UN_NEG || e->op == UN_NOT || e->op == UN_BITNOT)
            return static_const_check(s, e->a, allow_float, has_special, depth + 1);
        return false;
    case HX_BINARY:
        return static_const_check(s, e->a, allow_float, has_special, depth + 1) &&
               static_const_check(s, e->b, allow_float, has_special, depth + 1);
    case HX_CAST: {
        bool cast_float = allow_float;

        if (e->tyarg && e->tyarg->kind == HT_NAME && e->tyarg->def) {
            const HirDef *td = e->tyarg->def;
            const char *n;

            while (td && td->kind == DK_ALIAS && td->as.alias.head)
                td = td->as.alias.head;
            if (td && td->kind == DK_PRIM) {
                n = intern_str(s->in, td->name, NULL);
                if (n && (strcmp(n, "f32") == 0 || strcmp(n, "f64") == 0))
                    cast_float = true;
            }
        }
        return static_const_check(s, e->a, cast_float, has_special, depth + 1);
    }
    case HX_ARRAY:
    case HX_TUPLE:
    case HX_STRUCTLIT:
        for (uint32_t i = 0; i < e->list.n; i++) {
            if (!static_const_check(s, e->list.v[i], true, has_special, depth + 1))
                return false;
        }
        return true;
    default:
        return false;
    }
}

static const HirExpr *unwrap_coerce(const HirExpr *e) {
    while (e && e->kind == HK_COERCE) {
        const HirCore *c = hir_core(e);

        if (!c || c->kind != HK_COERCE || !c->u.coerce.operand)
            break;
        e = c->u.coerce.operand;
    }
    return e;
}

static bool sym_is(const HirDef *d, const char *want) {
    const char *n;

    if (!d || !d->name)
        return false;
    n = intern_str_any(d->name);
    return n && strcmp(n, want) == 0;
}

static bool named_type_expr(const HirExpr *e, const char *want) {
    const char *n;

    e = unwrap_coerce(e);
    if (!e)
        return false;
    if (e->kind == HX_QUAL || e->kind == HX_DEF) {
        if (sym_is(e->def, want))
            return true;
        if (e->name) {
            n = intern_str_any(e->name);
            if (n && strcmp(n, want) == 0)
                return true;
        }
        if (e->def && e->def->name) {
            n = intern_str_any(e->def->name);
            if (n && strcmp(n, want) == 0)
                return true;
        }
        return false;
    }
    if (e->kind == HX_CALL)
        return named_type_expr(e->a, want);
    return false;
}

/* Recognise a concurrency constant constructor call before typeck resolves
   the method: 1 Atomic.new, 2 Mutex.new, 3 RwLock.new, 4 Condvar.new. */
static int conc_ctor_kind(const HirExpr *e) {
    const HirExpr *cal;
    const char *nm;

    e = unwrap_coerce(e);
    if (!e || e->kind != HX_CALL)
        return 0;
    cal = e->a;
    if (!cal || cal->kind != HX_MEMBER || !cal->name)
        return 0;
    nm = intern_str_any(cal->name);
    if (!nm || strcmp(nm, "new") != 0)
        return 0;
    if (named_type_expr(cal->a, "Atomic"))
        return 1;
    if (named_type_expr(cal->a, "Mutex"))
        return 2;
    if (named_type_expr(cal->a, "RwLock"))
        return 3;
    if (named_type_expr(cal->a, "Condvar"))
        return 4;
    return 0;
}

/* `Atomic.new(c)` of std/atomic, recognised before typeck resolves the
   method (the CT stage runs first). */
bool ct_is_atomic_new_init(const HirExpr *e) {
    return conc_ctor_kind(e) == 1;
}

bool ct_is_conc_const_ctor_init(const HirExpr *e) {
    return conc_ctor_kind(e) != 0;
}

static bool atomic_arg_value(Sema *s, CtCtx *cx, const HirExpr *init, const CtVal **out) {
    const HirExpr *e = unwrap_coerce(init);
    const HirExpr *arg;
    const CtVal *v = NULL;
    int rc;

    if (!e || e->kind != HX_CALL || e->list.n != 1)
        return false;
    arg = e->list.v[0];
    rc = ct_eval_expr_ct(cx, arg, &v);
    if (rc != 0 || !v)
        return false;
    if (v->k != CV_INT && v->k != CV_BOOL)
        return false;
    if (out)
        *out = v;
    (void)s;
    return true;
}

int ct_eval_const_scalar(Sema *s, const HirExpr *e, uint64_t *out) {
    CtCtx *cx;
    const CtVal *v = NULL;
    int rc;

    if (!s || !e || !out)
        return 1;
    cx = ct_ctx_new(s, NULL, NULL, UINT32_MAX);
    rc = ct_eval_expr_ct(cx, e, &v);
    if (rc == 0 && v && v->k == CV_INT)
        *out = v->sgn ? (uint64_t)v->as.i : v->as.u;
    else if (rc == 0 && v && v->k == CV_BOOL)
        *out = v->as.b ? 1u : 0u;
    else
        rc = 1;
    ct_ctx_free(cx);
    return rc;
}

int ct_eval_const_value(Sema *s, const HirExpr *e, const CtVal **out) {
    CtCtx *cx;
    const CtVal *v = NULL;
    int rc;

    if (!s || !e || !out)
        return 1;
    cx = ct_ctx_new(s, NULL, NULL, UINT32_MAX);
    rc = ct_eval_expr_ct(cx, e, &v);
    ct_ctx_free(cx);
    if (rc == 0 && v) {
        *out = v;
        return 0;
    }
    *out = NULL;
    return 1;
}

static uint64_t g_steps;
static uint32_t g_consts;

int ct_eval_const(Sema *s, HirDef *cnst, const CtVal **out) {
    CtCtx *cx;
    int rc;

    if (!cnst || cnst->kind != DK_CONST) {
        *out = NULL;
        return 1;
    }
    if (cnst->as.cnst.cval) {
        *out = cnst->as.cnst.cval;
        return 0;
    }
    /* a float constant expression is Q119's own folding rule, not
       compile-time code; the interpreter is never asked to evaluate it. */
    if (ct_const_float_bits(s, cnst) != 0)
        return eval_float_const(s, cnst, out);
    if (cnst->state == DS_VALUE_DONE) {
        *out = NULL;
        return 0;
    }
    if (cnst->state == DS_EVALUATING) {
        sema_diag(s, SEV_ERROR, 606, cnst->pos, 0, "constant '%s' depends on itself",
                  intern_str(s->in, cnst->name, NULL));
        cnst->state = DS_ERROR;
        return 1;
    }
    cx = ct_ctx_new(s, cnst->unit, cnst->unit ? cnst->unit->scope : NULL, UINT32_MAX);
    if (!cnst->as.cnst.init) {
        const CtVal *iv = NULL;
        int ir = ct_const_intrinsic(cx, cnst, &iv);

        if (ir == 0) {
            *out = iv;
            cnst->state = DS_VALUE_DONE;
            ct_ctx_free(cx);
            return 0;
        }
        if (ir < 0) {
            cnst->state = DS_ERROR;
            ct_ctx_free(cx);
            return 1;
        }
    }
    {
        int ck = cnst->as.cnst.init ? conc_ctor_kind(cnst->as.cnst.init) : 0;

        if (ck != 0) {
            const HirExpr *call = unwrap_coerce(cnst->as.cnst.init);
            const CtVal *av = NULL;
            bool ok = false;

            if (ck == 1) {
                ok = atomic_arg_value(s, cx, cnst->as.cnst.init, &av);
            } else if (ck == 4) {
                ok = call && call->list.n == 0;
            } else if (call && call->list.n == 1) {
                ok = ct_eval_expr_ct(cx, call->list.v[0], &av) == 0 && av != NULL;
            }
            if (ok) {
                cnst->state = DS_VALUE_DONE;
                *out = NULL;
                ct_ctx_free(cx);
                return 0;
            }
            /* The argument is not a compile-time value: report it at the call,
               like any other constant initializer that cannot be folded. */
            sema_diag(s, SEV_ERROR, 511, cnst->as.cnst.init->pos, 0,
                      "call has no compile-time value");
            cnst->state = DS_ERROR;
            ct_ctx_free(cx);
            return 1;
        }
    }
    {
        bool has_special = false;
        bool allow_float = static_const_ty_agg(cnst->as.cnst.ty);

        if (cnst->as.cnst.init &&
            static_const_check(s, cnst->as.cnst.init, allow_float, &has_special, 0) &&
            has_special) {
            cnst->state = DS_VALUE_DONE;
            *out = NULL;
            return 0;
        }
    }
    cnst->state = DS_EVALUATING;
    {
        const CtVal *v = NULL;

        rc = ct_eval_expr_want(cx, cnst->as.cnst.init, cnst->as.cnst.ty, &v);
        g_steps += cx->steps;
        g_consts++;
        if (rc == 0) {
            cnst->as.cnst.cval = v;
            cnst->state = DS_VALUE_DONE;
            *out = v;
        } else {
            cnst->state = DS_ERROR;
        }
    }
    ct_ctx_free(cx);
    return rc;
}

void ct_stats(uint64_t *steps, uint32_t *consts) {
    if (steps)
        *steps = g_steps + ct_expand_steps_total();
    if (consts)
        *consts = g_consts;
}

int ct_eval_u64(Sema *s, const HirExpr *e, uint64_t *out) {
    CtCtx *cx = ct_ctx_new(s, NULL, NULL, UINT32_MAX);
    const CtVal *v = NULL;
    int rc = ct_eval_expr_ct(cx, e, &v);

    if (rc == 0 && v && v->k == CV_INT)
        *out = (uint64_t)v->as.i;
    else
        rc = 1;
    ct_ctx_free(cx);
    return rc;
}
