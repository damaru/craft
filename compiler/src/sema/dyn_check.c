#include "dyn_check.h"

#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "sema/collect.h"
#include "sema/gen_hir.h"
#include "sema/hir_core.h"
#include "sema/dynobj.h"
#include "sema/hir.h"
#include "sema/reqs.h"
#include "sema/tc.h"

/* generics MD-2: trait-object coercion, dispatch, reborrow and cast in the type checker's
   checker (spec/generics.md §5, Q54, Q135, Q154; Requirements 24 and 25).

   The type-level decisions live in the generics stage's dynobj_* library; this file is the
   bridge to the Tc in hand: it finds the session's GenCtx and the body's Env,
   maps a DynCoerceRes outcome to the spec's error code (E300 for a shared
   borrow to dyn_mut and every other mismatch, E505 for an unsatisfied or
   object-unsafe requirement and a failed Send/Sync bound), and rewrites a
   trait-object method call into an HK_REQCALL node with RQ_DYN so borrowck sees the
   operation, the receiver and the mode of the dispatch.

   The `dyn_can_call` answer is E003 when a `self: mut(T)` operation is called
   through a `dyn_ref` (or a non-`var` `dyn_own`), matching the §6.7 receiver
   table; a `self: own(T)` call through a non-owning mode is the E300 cell. */

static GenCtx *dyn_gen(Tc *tc) {
    if (!tc || !tc->sema)
        return NULL;
    return gen_ctx(tc->sema);
}

/* The assumption environment of the definition being checked: the generics stage's body
   environment when one is installed, else the environment gen_body_env builds
   for the enclosing function (a non-generic body still needs its implied
   bounds for an abstract payload). */
static const Env *dyn_env(Tc *tc, GenCtx *g) {
    const Env *e = (const Env *)tc_genv(tc);

    if (e)
        return e;
    e = gen_env(g);
    if (e)
        return e;
    if (tc->fn)
        return gen_body_env(g, genh_decl(tc->fn));
    return NULL;
}

static ReqId req_of_dyn(GenCtx *g, const Type *dyn) {
    ReqId rid;

    if (!g || !dyn || dyn->kind != TY_DYN || !dyn->decl)
        return 0;
    rid = req_by_decl(g, dyn->decl);
    if (!rid)
        rid = gen_collect_req(g, dyn->decl);
    return rid;
}

static const char *sym_text(Tc *tc, Sym s) {
    if (!s)
        return "?";
    if (tc && tc->tctx) {
        const char *p = tyctx_sym_str(tc->tctx, s);

        if (p && *p)
            return p;
    }
    return "?";
}

static const char *dyn_form_name(DynKind k, bool binding_is_var) {
    switch (k) {
    case DYN_REF: return "dyn_ref";
    case DYN_MUT: return "dyn_mut";
    case DYN_OWN: return binding_is_var ? "dyn_own" : "const dyn_own";
    }
    return "dyn";
}

static const char *self_mode_name(SelfMode m) {
    switch (m) {
    case SELF_REF: return "self: ref(T)";
    case SELF_MUT: return "self: mut(T)";
    case SELF_OWN: return "self: own(T)";
    default:       return "self: T";
    }
}

/* A typeck place test local to this file: dyn_check.c cannot include sugar.h
   together with reqs.h (the two declare different `SelfMode` enums), so the
   receiver mutability rule of auto-deref.c is repeated here. */
static bool dyn_is_place(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_INDEX:
    case HX_DEREF:
    case HK_DEREF_BI:
    case HK_INDEX_BI:
    case HK_FIELD_TUPLE:
        return true;
    case HX_DEF:
    case HX_QUAL:
        return e->def && (e->def->kind == DK_VAR || e->def->kind == DK_CONST);
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD);
    case HX_UNARY:
        return e->op == UN_DEREF;
    default:
        return false;
    }
}

static bool dyn_base_shared(const HirExpr *e) {
    const Type *t = (e && e->a) ? ty_prune(e->a->ty) : NULL;

    return t && t->kind == TY_REF;
}

static bool dyn_place_mutable(const HirExpr *e) {
    if (!e)
        return false;
    switch (e->kind) {
    case HX_LOCAL:
    case HX_DEF:
    case HX_QUAL:
        return e->def && (e->def->flags & DF_MUTABLE);
    case HX_MEMBER:
        return !(e->def && e->def->kind == DK_METHOD) && !dyn_base_shared(e) &&
               dyn_place_mutable(e->a);
    case HX_INDEX:
    case HK_INDEX_BI: {
        const Type *t = e->a ? ty_prune(e->a->ty) : NULL;

        if (t && t->kind == TY_PTR)
            return !(t->elem && ty_prune(t->elem)->kind == TY_CONST);
        return !dyn_base_shared(e) && dyn_place_mutable(e->a);
    }
    case HK_FIELD_TUPLE:
        return !dyn_base_shared(e) && dyn_place_mutable(e->a);
    case HX_DEREF:
    case HK_DEREF_BI:
    case HX_UNARY: {
        const Type *t;

        if (e->kind == HX_UNARY && e->op != UN_DEREF)
            return false;
        t = ty_prune(e->a ? e->a->ty : NULL);
        if (!t)
            return false;
        switch (t->kind) {
        case TY_MUT:
            return true;
        case TY_OWN:
            return dyn_place_mutable(e->a);
        case TY_GC:
            return false;
        case TY_PTR:
            return !(t->elem && ty_prune(t->elem)->kind == TY_CONST);
        default:
            return false;
        }
    }
    default:
        return false;
    }
}

/* The §6.7/§5 receiver adjustment for a trait-object call: a reborrow of a
   dyn_mut or dyn_own receiver with self: ref/mut becomes the dyn_ref/dyn_mut
   reborrow node (BO_RECV), and a self: own call records the move. */
static const Type *dyn_adjust_recv(Tc *tc, HirExpr *recv, const Type *rt,
                                   SelfMode mode) {
    const Type *dyn = ty_prune(rt);
    DynKind kind;
    bool excl = false, reborrow = false;

    if (!dyn || dyn->kind != TY_DYN)
        return rt;
    kind = (DynKind)(dyn->aux & 3);
    if (mode == SELF_OWN) {
        recv->flags2 = (recv->flags2 & ~(uint32_t)F2_USE_MASK) | (uint32_t)F2_USE_MOVE;
        return dyn;
    }
    if (mode != SELF_REF && mode != SELF_MUT)
        return dyn;
    if (kind == DYN_MUT) {
        reborrow = true;
        excl = mode == SELF_MUT;
    } else if (kind == DYN_OWN) {
        reborrow = true;
        excl = mode == SELF_MUT;
    }
    if (!reborrow)
        return dyn;
    {
        const Type *nt = tc_dyn_reborrow_type(tc, dyn, excl);
        HirExpr *op;
        HirCore *c;
        Pos pos;
        uint32_t hyg;
        const Node *ast;

        if (!nt)
            return NULL;
        op = hexpr_new(tc->sema, (HirExprKind)recv->kind, recv->pos);
        if (!op)
            return NULL;
        *op = *recv;
        pos = recv->pos;
        hyg = recv->hyg;
        ast = recv->ast;
        memset(recv, 0, sizeof *recv);
        recv->kind = HK_BORROW_CORE;
        recv->pos = pos;
        recv->hyg = hyg;
        recv->ast = ast;
        recv->a = op;
        recv->ty = nt;
        c = arena_alloc(tc->sema->arena, sizeof *c);
        memset(c, 0, sizeof *c);
        c->kind = HK_BORROW_CORE;
        c->u.borrow.excl = excl;
        c->u.borrow.temp = false;
        c->u.borrow.origin = BO_RECV;
        recv->ext = c;
        return nt;
    }
}

/* The E505 text for an object-safety failure, matching dynobj_ctor.c's
   message (MC-5: operation-level failures name the operation, a
   requirement-level failure names the requirement's own parameter). */
static const char *obj_why_text(ObjWhy why) {
    switch (why) {
    case OBJ_MULTI_PARAM_REQ: return "it must have exactly one type parameter";
    case OBJ_REQ_CONST_PARAM: return "it has a const parameter";
    case OBJ_OWN_PARAMS: return "the operation has its own type or const parameters";
    case OBJ_OWN_CONSTRAINT: return "the operation has a requirement constraint of its own";
    case OBJ_T_NOT_RECEIVER: return "a type parameter appears other than as the receiver";
    case OBJ_OK: break;
    }
    return "it is not object safe";
}

static unsigned report_not_object_safe(Tc *tc, HirExpr *e, GenCtx *g, const Type *want) {
    ReqId rid = req_of_dyn(g, want);
    const Req *q = rid ? req_get(g, rid) : NULL;
    uint32_t bad = 0;
    ObjWhy why = OBJ_OK;

    if (!q) {
        e->ty = tc_err(tc, e->pos, E_505, "the trait object's requirement is not a requirement");
        return E_505;
    }
    if (!dyn_object_safe(g, rid, &bad, &why)) {
        const char *rname = sym_text(tc, q->name);

        if (why == OBJ_MULTI_PARAM_REQ || why == OBJ_REQ_CONST_PARAM) {
            e->ty = tc_err(tc, e->pos, E_505,
                           "requirement `%s` is not object safe: %s", rname, obj_why_text(why));
            return E_505;
        }
        {
            const char *opname = (bad < q->nops && q->ops[bad].name)
                                     ? sym_text(tc, q->ops[bad].name) : "?";

            e->ty = tc_err(tc, e->pos, E_505,
                           "requirement `%s` is not object safe: operation `%s`: %s",
                           rname, opname, obj_why_text(why));
            return E_505;
        }
    }
    e->ty = tc_err(tc, e->pos, E_505, "the trait object's requirement is not object safe");
    return E_505;
}

/* Map one dyn_coerce outcome to the spec's diagnostic. `src` is the source
   borrow/own type and `want` the trait object. */
static unsigned coerce_fail(Tc *tc, HirExpr *e, GenCtx *g, const Type *src,
                            const Type *want, DynCoerceRes r) {
    char hs[192], ws[192], ps[192];

    ty_str_buf(tc->tctx, src, hs, sizeof hs);
    ty_str_buf(tc->tctx, want, ws, sizeof ws);
    switch (r) {
    case DCO_SHARED_TO_MUT:
        e->ty = tc_err(tc, e->pos, E_300,
                       "a shared borrow cannot coerce to '%s': a shared borrow never "
                       "becomes dyn_mut", ws);
        return E_300;
    case DCO_BORROW_IN_OWN:
        e->ty = tc_err(tc, e->pos, E_300,
                       "a borrow cannot coerce to '%s': dyn_own needs an owned payload", ws);
        return E_300;
    case DCO_NOT_OBJECT_SAFE:
        return report_not_object_safe(tc, e, g, want);
    case DCO_NO_SAT: {
        ReqId rid = req_of_dyn(g, want);
        const Req *q = rid ? req_get(g, rid) : NULL;

        ps[0] = '?';
        ps[1] = '\0';
        if (src->elem)
            ty_str_buf(tc->tctx, src->elem, ps, sizeof ps);
        e->ty = tc_err(tc, e->pos, E_505,
                       "the payload type '%s' does not satisfy requirement `%s`",
                       ps, q ? sym_text(tc, q->name) : "?");
        return E_505;
    }
    case DCO_BOUND:
        e->ty = tc_err(tc, e->pos, E_505,
                       "the payload type of '%s' does not satisfy its Send/Sync bound", ws);
        return E_505;
    case DCO_MODE:
        if (want->n && want->kids && want->kids[0] && src->elem) {
            ty_str_buf(tc->tctx, src->elem, ps, sizeof ps);
            {
                char pp[192];

                ty_str_buf(tc->tctx, want->kids[0], pp, sizeof pp);
                e->ty = tc_err(tc, e->pos, E_300,
                               "type mismatch: payload '%s' does not match the written "
                               "payload '%s' of '%s'", ps, pp, ws);
                return E_300;
            }
        }
        e->ty = tc_err(tc, e->pos, E_300,
                       "type mismatch: cannot coerce '%s' to '%s'", hs, ws);
        return E_300;
    case DCO_OK:
        break;
    }
    return 0;
}

/* Check one coercion against a trait-object target; 0 on success. */
static unsigned check_coerce(Tc *tc, HirExpr *e, const Type *have, const Type *want) {
    GenCtx *g = dyn_gen(tc);
    const Type *src = ty_prune(have);
    const Type *w = ty_prune(want);
    DynCoerce dc;
    DynCoerceRes r;

    if (!g) {
        e->ty = tc_err(tc, e->pos, E_399,
                       "trait-object coercion requires the generics stage");
        return E_399;
    }
    r = dyn_coerce(g, dyn_env(tc, g), src, w, &dc, e, e->pos);
    if (r == DCO_OK)
        return 0;
    return coerce_fail(tc, e, g, src, w, r);
}

unsigned tc_dyn_coerce_into(Tc *tc, HirExpr *e, const Type *have, const Type *want) {
    if (!tc || !e || !have || !want)
        return E_399;
    return check_coerce(tc, e, have, want);
}

unsigned tc_dyn_cast(Tc *tc, HirExpr *e, const Type *from, const Type *to) {
    const Type *f, *t;

    if (!tc || !e || !from || !to)
        return E_399;
    f = ty_prune(from);
    t = ty_prune(to);
    if (f->kind == TY_DYN && t->kind == TY_DYN) {
        if (f->shape == t->shape)
            return 0;
        {
            char fs[192], ts[192];

            ty_str_buf(tc->tctx, f, fs, sizeof fs);
            ty_str_buf(tc->tctx, t, ts, sizeof ts);
            e->ty = tc_err(tc, e->pos, E_314, "cannot cast '%s' to '%s'", fs, ts);
            return E_314;
        }
    }
    if (f->kind == TY_DYN) {
        char fs[192], ts[192];

        ty_str_buf(tc->tctx, f, fs, sizeof fs);
        ty_str_buf(tc->tctx, t, ts, sizeof ts);
        e->ty = tc_err(tc, e->pos, E_314, "cannot cast '%s' to '%s'", fs, ts);
        return E_314;
    }
    return check_coerce(tc, e, f, t);
}

const Type *tc_dyn_reborrow_type(Tc *tc, const Type *dyn_ty, bool exclusive) {
    GenCtx *g = dyn_gen(tc);
    const Type *nt;
    DynKind k, nk;
    const Region *b;
    uint8_t bounds;

    if (!tc || !tc->tctx || !dyn_ty || dyn_ty->kind != TY_DYN)
        return NULL;
    k = (DynKind)(dyn_ty->aux & 3);
    if (exclusive && k == DYN_REF)
        return NULL;
    b = region_elided(tc->tctx);
    if (g) {
        nt = dyn_reborrow_type(g, dyn_ty, exclusive, b);
        if (nt)
            return nt;
    }
    /* The same construction as dynobj_reborrow.c when no GenCtx is at hand. */
    bounds = (uint8_t)(dyn_ty->aux >> 2);
    nk = exclusive ? DYN_MUT : DYN_REF;
    return ty_dyn(tc->tctx, nk, dyn_ty->decl, dyn_ty->kids, dyn_ty->n, b, bounds);
}

/* Build the HK_REQCALL replacement of `e` (spec/generics.md §5: dispatch is
   named in the trait object's type; lower reads RQ_DYN and the vtable). */
static void rewrite_reqcall(Tc *tc, HirExpr *e, const void *req, Sym opname,
                            HirExpr **args, uint32_t nargs, const Type *ret) {
    HirExpr *call;
    HirExprs list;
    Pos pos = e->pos;
    uint32_t hyg = e->hyg;
    const Node *ast = e->ast;
    uint32_t f2 = e->flags2;
    uint32_t i;

    list.v = arena_alloc(tc->sema->arena, (size_t)nargs * sizeof *list.v);
    list.n = nargs;
    for (i = 0; i < nargs; i++)
        list.v[i] = args[i];
    call = hir_mk_reqcall(tc->sema, pos, req, opname, (HirTys){ NULL, 0 },
                          list, RQ_DYN);
    call->ty = ret;
    call->hyg = hyg;
    call->ast = ast;
    *e = *call;
    e->flags2 = f2;
}

/* The shared dispatch: `recv` has type `rt` (a TY_DYN over `q`), `args` are
   the explicit arguments after the receiver, and `op` is the operation of `q`
   named `opname`. */
static const Type *dispatch(Tc *tc, HirExpr *e, HirExpr *recv,
                            const Type *rt, HirExpr *const *args, uint32_t nargs,
                            Sym opname, const Req *q, const ReqOp *op) {
    const Type *dyn = ty_prune(rt);
    const Type *sig;
    DynKind kind;
    bool binding_is_var, bad = false;
    const Type *adj;
    HirExpr **all = NULL;
    uint32_t i, expected;

    if (!dyn || dyn->kind != TY_DYN || !q || !op) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    if (!op->sig || op->sig->kind != TY_FN || op->sig->n == 0) {
        e->ty = tc_err(tc, e->pos, E_399, "operation `%s` has no signature",
                       sym_text(tc, opname));
        return e->ty;
    }
    sig = op->sig;
    kind = (DynKind)(dyn->aux & 3);
    binding_is_var = !dyn_is_place(recv) || dyn_place_mutable(recv);

    /* The mode x receiver table (dyn_can_call): a `self: mut(T)` call through
       a shared object (or a non-`var` dyn_own) is E003; a `self: own(T)` call
       through a mode that does not own is the E300 cell. */
    if (!dyn_can_call(kind, binding_is_var, op->self)) {
        e->ty = tc_err(tc, e->pos,
                       op->self == SELF_OWN ? E_300 : E_003,
                       "%s cannot take a receiver of form '%s'",
                       self_mode_name(op->self), dyn_form_name(kind, binding_is_var));
        return e->ty;
    }

    expected = sig->n - 1;
    if (nargs != expected) {
        e->ty = tc_err(tc, e->pos, E_300,
                       "`%s` expects %u argument%s, found %u", sym_text(tc, opname),
                       (unsigned)expected, expected == 1 ? "" : "s", (unsigned)nargs);
        return e->ty;
    }

    /* The receiver adjustment (§6.7): a reborrow through a dyn_mut/dyn_own
       becomes dyn_ref/dyn_mut, a `self: own` call records the move. */
    adj = dyn_adjust_recv(tc, recv, rt, op->self);
    if (!adj) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }

    all = arena_alloc(tc->sema->arena, (size_t)(nargs + 1) * sizeof *all);
    all[0] = recv;
    for (i = 0; i < nargs; i++) {
        all[i + 1] = args[i];
        if (!args[i])
            continue;
        if (args[i]->kind == HX_TYPE) {
            args[i]->ty = ty_err(tc->tctx);
            (void)tc_err(tc, args[i]->pos, E_308,
                         "a type was given where a value is expected");
            bad = true;
            continue;
        }
        (void)tc_coerce(tc, args[i], sig->kids[1 + i]);
        if (args[i]->ty && (args[i]->ty->kind == TY_ERR ||
                            (args[i]->ty->flags & TF_HAS_ERR)))
            bad = true;
    }
    if (bad) {
        e->ty = ty_err(tc->tctx);
        return e->ty;
    }
    rewrite_reqcall(tc, e, dyn->decl, opname, all, nargs + 1, sig->elem);
    return e->ty;
}

const Type *tc_dyn_method_call(Tc *tc, HirExpr *call, const Type *recv_ty, Sym name) {
    HirExpr *callee, *recv;
    const Type *dyn, *r;
    GenCtx *g;
    ReqId rid;
    const Req *q;
    int oi;
    char ts[192];

    if (!tc || !call || !recv_ty || !name)
        return NULL;
    dyn = ty_prune(recv_ty);
    if (!dyn || dyn->kind != TY_DYN)
        return NULL;
    callee = call->a;
    recv = callee ? callee->a : NULL;
    if (!recv)
        return NULL;
    g = dyn_gen(tc);
    rid = req_of_dyn(g, dyn);
    q = rid ? req_get(g, rid) : NULL;
    oi = q ? req_op_index(q, name) : -1;
    if (!q || oi < 0) {
        ty_str_buf(tc->tctx, dyn, ts, sizeof ts);
        call->ty = tc_err(tc, call->pos, E_200, "type '%s' has no method '%s'",
                          ts, sym_text(tc, name));
        return call->ty;
    }
    r = dispatch(tc, call, recv, recv->ty, call->list.v, call->list.n,
                 name, q, &q->ops[oi]);
    return r;
}

const Type *tc_dyn_qual_call(Tc *tc, HirExpr *call, const Req *r, const ReqOp *op,
                             uint32_t opi, HirExpr *const *vals, uint32_t nval) {
    HirExpr *recv;
    const Type *dyn, *res;
    GenCtx *g;
    ReqId rid;
    (void)opi;

    if (!tc || !call || !r || !op || !vals || nval < 1)
        return NULL;
    recv = vals[0];
    if (!recv || !recv->ty)
        return NULL;
    dyn = ty_prune(recv->ty);
    if (!dyn || dyn->kind != TY_DYN)
        return NULL;
    g = dyn_gen(tc);
    rid = req_of_dyn(g, dyn);
    if (!rid || rid != r->id)
        return NULL;
    res = dispatch(tc, call, recv, recv->ty, vals + 1, nval - 1, op->name, r, op);
    return res;
}
