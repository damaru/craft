#include "lower/vtable.h"

#include <stdio.h>
#include <string.h>

#include "ctype_int.h"
#include "lower/emit_int.h"
#include "lower/mono.h"
#include "sema/generics.h"
#include "sema/hir.h"
#include "sema/reqs.h"

/* Trait-object vtables and dispatch (spec/generics.md §5, Q135, Q154).

   A toolchain protocol R(P) is emitted as a C vtable struct with one
   function-pointer slot per operation, in operation order, plus a drop slot
   for dyn_own. Each slot points at a thunk `static Ret t(void *self,...)`
   that casts self back to the payload type and calls the implementation's
   bound function. The trait object itself is the two-word {data, vt} struct
   spelled by ctype.c. */

static GenCtx *emit_gen(Emit *e) {
    if (!e)
        return NULL;
    if (e->gen)
        return e->gen;
    if (e->o && e->o->gen)
        return e->o->gen;
    return NULL;
}

static bool vfail(Emit *e, const char *msg) {
    if (!e)
        return false;
    if (e->cw) {
        cw_set_emit_err(e->cw, msg);
        cw_printf(e->cw, CW_FUNCS, "/* %s */\n", msg);
    }
    e->failed = true;
    return false;
}

static const HirDef *canon(const HirDef *d) {
    const HirDef *c = d ? genh_canon_def(d) : NULL;

    return c ? c : d;
}

static void ensure_typed(Emit *e, const HirDef *d) {
    if (e && e->sema && d && !d->ty &&
        (d->kind == DK_FN || d->kind == DK_METHOD ||
         d->kind == DK_FOREIGN_FN))
        (void)tc_item_type(e->sema, (HirDef *)d);
}

/* Queue one thunk definition for the current writer. The definition is
   appended after the enclosing function body closes (emit_dyn_flush). */
static bool dyn_queue(Emit *e, Cw *w, const char *text) {
    Arena *a = (e && e->a) ? e->a : (w ? cw_arena(w) : NULL);
    uint32_t cap;
    char **np;
    Cw **nw;
    char *copy;

    if (!e || !w || !text || !a)
        return false;
    copy = (char *)arena_strndup(a, text, strlen(text));
    if (!copy)
        return false;
    if (e->ndyn_pending == e->capdyn_pending) {
        cap = e->capdyn_pending ? e->capdyn_pending * 2u : 8u;
        np = (char **)arena_alloc(a, cap * sizeof *np);
        nw = (Cw **)arena_alloc(a, cap * sizeof *nw);
        if (!np || !nw)
            return false;
        if (e->ndyn_pending) {
            memcpy(np, e->dyn_pending, e->ndyn_pending * sizeof *np);
            memcpy(nw, e->dyn_pending_cw, e->ndyn_pending * sizeof *nw);
        }
        e->dyn_pending = np;
        e->dyn_pending_cw = nw;
        e->capdyn_pending = cap;
    }
    e->dyn_pending[e->ndyn_pending] = copy;
    e->dyn_pending_cw[e->ndyn_pending] = w;
    e->ndyn_pending++;
    return true;
}

void emit_dyn_flush(Emit *e) {
    uint32_t i;

    if (!e || !e->ndyn_pending)
        return;
    for (i = 0; i < e->ndyn_pending; i++) {
        Cw *w = e->dyn_pending_cw ? e->dyn_pending_cw[i] : NULL;

        if (w && e->dyn_pending && e->dyn_pending[i])
            cw_printf(w, CW_FUNCS, "%s", e->dyn_pending[i]);
    }
    e->ndyn_pending = 0;
}

static ReqId req_for_dyn(Emit *e, const Type *dyn, const Req **out_req) {
    GenCtx *g = emit_gen(e);
    const HirDef *rd;
    ReqId rid;

    if (out_req)
        *out_req = NULL;
    if (!g || !dyn || dyn->kind != TY_DYN || !dyn->decl)
        return 0;
    rd = canon((const HirDef *)dyn->decl);
    rid = rd ? req_by_decl(g, (Decl)rd) : 0;
    if (!rid && rd)
        rid = gen_collect_req(g, (Decl)rd);
    if (out_req && rid)
        *out_req = req_get(g, rid);
    return rid;
}

static bool resolve_payload(Emit *e, GenCtx *g, ReqId rid, const Type *payload,
                            Resolution *res, const Sat **sat) {
    const Env *env;

    if (sat)
        *sat = NULL;
    if (!e || !g || !rid || !payload)
        return false;
    env = (e->fn ? env_of(g, (Decl)e->fn) : gen_env(g));
    if (!env)
        env = gen_env(g);
    *res = req_resolve(g, env, rid, &payload, 1, RM_STRICT);
    if (res->kind == RES_FOUND && res->sat) {
        if (sat)
            *sat = res->sat;
        return true;
    }
    return false;
}

static const char *self_param_ty(SelfMode m) {
    return m == SELF_REF ? "const void *" : "void *";
}

static const char *op_ret_ctype(Emit *e, const ReqOp *op) {
    const Type *t = op && op->sig && op->sig->kind == TY_FN ? op->sig->elem : NULL;

    if (!t || em_is_void(t))
        return "void";
    return em_type_name(e, t);
}

static const char *op_param_ctype(Emit *e, const ReqOp *op, uint32_t k) {
    const Type *t = op && op->sig && op->sig->kind == TY_FN &&
                            k < op->sig->n
                        ? op->sig->kids[k] : NULL;

    if (!t || em_is_void(t))
        return "void";
    return em_type_name(e, t);
}

/* Struct definition of the protocol's vtable (once per C file). */
static bool ensure_vtable_type(Emit *e, const Type *dyn, const Req *req) {
    const char *vt = cty_vtable_name(e->cw, dyn);
    char *key;

    if (!vt || !req)
        return false;
    key = em_fmt(e, "vtdef:%s", vt);
    if (!cw_once(e->cw, key))
        return true;
    {
        Sb b;
        uint32_t i;

        sb_init(&b);
        sb_printf(&b, "struct %s {\n", vt);
        for (i = 0; i < req->nops; i++) {
            const ReqOp *op = &req->ops[i];
            const char *rt = op_ret_ctype(e, op);

            if (!rt) {
                sb_free(&b);
                return vfail(e, "E600-slice: cannot spell result of protocol operation");
            }
            sb_printf(&b, "    %s (*o%u)(%s", rt, (unsigned)i,
                      self_param_ty(op->self));
            for (uint32_t k = 1; op->sig && op->sig->kind == TY_FN &&
                                k < op->sig->n; k++) {
                const char *pt = op_param_ctype(e, op, k);

                if (!pt) {
                    sb_free(&b);
                    return vfail(e, "E600-slice: cannot spell parameter of protocol operation");
                }
                sb_printf(&b, ", %s", pt);
            }
            sb_puts(&b, ");\n");
        }
        sb_puts(&b, "    void (*drop)(void *);\n};\n");
        cw_printf(e->cw, CW_TYPES, "%s", sb_str(&b));
        sb_free(&b);
    }
    return true;
}

static const HirDef *bound_of(const Sat *sat, uint32_t opi, uint32_t *bindex) {
    uint32_t k;

    if (!sat || !sat->binds)
        return NULL;
    for (k = 0; k < sat->nbinds; k++) {
        if (sat->binds[k].op == opi) {
            if (bindex)
                *bindex = k;
            return canon((const HirDef *)sat->binds[k].fn);
        }
    }
    return NULL;
}

/* Type arguments of a bound function of a generic implementation. */
static uint32_t sat_targs(const Resolution *res, const Sat *sat,
                          const Type **out, uint32_t cap) {
    uint32_t i, n = 0;

    if (!res || !sat || !sat->gen.params)
        return 0;
    for (i = 0; i < sat->gen.nparams && n < cap; i++) {
        const TyArg *ta;

        if (sat->gen.params[i].kind != GP_TYPE)
            continue;
        ta = subst_get(&res->sb, sat->def, i);
        if (!ta && sat->gen.owner && sat->gen.owner != sat->def)
            ta = subst_get(&res->sb, sat->gen.owner, i);
        if (ta && ta->k == TA_TYPE && ta->ty)
            out[n++] = ta->ty;
        else
            return 0;
    }
    return n;
}

/* Drop thunk of a trait-object vtable: run the payload's Drop implementation
   if it has one, then free the boxed payload allocation (generics.md §5). */
static bool emit_drop_thunk(Emit *e, const Type *dyn, const Type *payload) {
    GenCtx *g = emit_gen(e);
    const char *tname, *pct;
    char *key;
    const char *dname = NULL;
    ReqId drid;
    Sb body;

    if (!e || !e->cw || !g || !dyn || !payload)
        return false;
    tname = cty_dyn_drop_thunk_name(e->cw, dyn, payload);
    pct = em_type_name(e, payload);
    if (!tname || !pct)
        return vfail(e, "E600-slice: cannot name trait-object drop thunk");
    key = em_fmt(e, "dynth:%s", tname);
    if (!cw_once(e->cw, key))
        return true;
    drid = req_known(g, PR_DROP);
    if (drid) {
        const Env *env = e->fn ? env_of(g, e->fn) : gen_env(g);
        Resolution dres;

        if (!env)
            env = gen_env(g);
        dres = req_resolve(g, env, drid, &payload, 1, RM_STRICT);
        if (dres.kind == RES_FOUND && dres.sat) {
            const Sat *dsat = dres.sat;
            const Req *dreq = req_get(g, drid);
            const HirDef *bound = NULL;
            int opi = dreq && dreq->nops ? 0 : -1;
            uint32_t i;

            for (i = 0; i < dsat->nbinds; i++) {
                if (opi < 0 || (int)dsat->binds[i].op == opi) {
                    bound = canon((const HirDef *)dsat->binds[i].fn);
                    break;
                }
            }
            if (bound) {
                ensure_typed(e, bound);
                if (e->mono && lv_fn_needs_mono(bound)) {
                    const Type *sta[16];
                    uint32_t nsta = sat_targs(&dres, dsat, sta, 16);
                    const Inst *in = mono_request(e->mono, bound, sta, nsta,
                                                  NULL, 0);

                    dname = in ? name_inst(e, in) : name_def(e, bound);
                } else {
                    if (bound->unit != e->hu && (bound->flags & DF_PUB))
                        (void)emit_pub_import_proto(e, bound);
                    dname = name_def(e, bound);
                }
            }
        }
    }
    cw_printf(e->cw, CW_PROTOS, "static void %s(void *self);\n", tname);
    sb_init(&body);
    sb_printf(&body, "static void %s(void *self)\n{\n", tname);
    sb_puts(&body, "    if (self == 0) return;\n");
    if (dname && *dname)
        sb_printf(&body, "    %s((%s *)self);\n", dname, pct);
    cw_include(e->cw, "stdlib.h", true);
    sb_puts(&body, "    free(self);\n}\n");
    (void)dyn_queue(e, e->cw, sb_str(&body));
    sb_free(&body);
    return true;
}

static bool emit_thunk(Emit *e, const Type *dyn, const Type *payload,
                       const Req *req, const Resolution *res, const Sat *sat,
                       uint32_t opi) {
    const ReqOp *op = req && opi < req->nops ? &req->ops[opi] : NULL;
    const char *tname;
    char *key;
    const HirDef *bound;
    const char *bname;
    const char *rt, *pct;
    Sb proto, body;

    if (!op || !op->sig || op->sig->kind != TY_FN)
        return vfail(e, "E600-slice: protocol operation has no signature");
    tname = cty_dyn_thunk_name(e->cw, dyn, payload, opi);
    if (!tname)
        return vfail(e, "E600-slice: cannot name trait-object thunk");
    key = em_fmt(e, "dynth:%s", tname);
    if (!cw_once(e->cw, key))
        return true;
    bound = bound_of(sat, opi, NULL);
    if (!bound)
        return vfail(e, "E600-slice: trait-object operation has no bound function");
    ensure_typed(e, bound);
    if (e->mono && lv_fn_needs_mono(bound)) {
        const Type *sta[16];
        uint32_t nsta = sat_targs(res, sat, sta, 16);
        const Inst *in = mono_request(e->mono, bound, sta, nsta, NULL, 0);

        bname = in ? name_inst(e, in) : name_def(e, bound);
    } else {
        if (bound->unit != e->hu && (bound->flags & DF_PUB))
            (void)emit_pub_import_proto(e, bound);
        bname = name_def(e, bound);
    }
    if (!bname || !*bname)
        return vfail(e, "E600-slice: trait-object bound function has no C name");
    rt = op_ret_ctype(e, op);
    pct = em_type_name(e, payload);
    if (!rt || !pct)
        return vfail(e, "E600-slice: cannot spell trait-object payload type");
    sb_init(&proto);
    sb_printf(&proto, "static %s %s(%s self", rt, tname, self_param_ty(op->self));
    for (uint32_t k = 1; op->sig->n && k < op->sig->n; k++) {
        const char *pt = op_param_ctype(e, op, k);

        if (!pt) {
            sb_free(&proto);
            return vfail(e, "E600-slice: cannot spell trait-object parameter");
        }
        sb_printf(&proto, ", %s p%u", pt, (unsigned)k);
    }
    sb_putc(&proto, ')');
    cw_printf(e->cw, CW_PROTOS, "%s;\n", sb_str(&proto));
    sb_init(&body);
    sb_printf(&body, "%s\n{\n    ", sb_str(&proto));
    if (strcmp(rt, "void") == 0)
        sb_printf(&body, "%s((%s%s *)self",
                  bname, op->self == SELF_REF ? "const " : "", pct);
    else
        sb_printf(&body, "return %s((%s%s *)self",
                  bname, op->self == SELF_REF ? "const " : "", pct);
    for (uint32_t k = 1; op->sig->n && k < op->sig->n; k++)
        sb_printf(&body, ", p%u", (unsigned)k);
    sb_puts(&body, ");\n}\n");
    (void)dyn_queue(e, e->cw, sb_str(&body));
    sb_free(&body);
    sb_free(&proto);
    return true;
}

static bool ensure_vtable(Emit *e, const Type *dyn, const Type *payload,
                          const char **out_var) {
    GenCtx *g = emit_gen(e);
    const Req *req = NULL;
    ReqId rid;
    Resolution res;
    const Sat *sat = NULL;
    const char *var, *vt;
    char *key;
    uint32_t i;

    if (out_var)
        *out_var = NULL;
    if (!e || !e->cw || !g || !dyn || !payload)
        return false;
    payload = ty_prune(payload);
    if (!payload || payload->kind == TY_PARAM || payload->kind == TY_ERR ||
        payload->kind == TY_VAR)
        return vfail(e, "E600-slice: trait-object payload is not concrete at lowering");
    rid = req_for_dyn(e, dyn, &req);
    if (!rid || !req)
        return vfail(e, "E600-slice: trait-object protocol is not collected");
    if (req->nops > 0 && !resolve_payload(e, g, rid, payload, &res, &sat))
        return vfail(e, "E600-slice: no implementation for trait-object payload");
    if (!ensure_vtable_type(e, dyn, req))
        return false;
    for (i = 0; i < req->nops; i++)
        if (!emit_thunk(e, dyn, payload, req, &res, sat, i))
            return false;
    if (!emit_drop_thunk(e, dyn, payload))
        return false;
    var = cty_dyn_vtable_var(e->cw, dyn, payload);
    vt = cty_vtable_name(e->cw, dyn);
    if (!var || !vt)
        return vfail(e, "E600-slice: cannot name trait-object vtable");
    key = em_fmt(e, "vtvar:%s", var);
    if (cw_once(e->cw, key)) {
        Sb b;

        sb_init(&b);
        sb_printf(&b, "static const %s %s = {", vt, var);
        for (i = 0; i < req->nops; i++) {
            const char *tn = cty_dyn_thunk_name(e->cw, dyn, payload, i);

            sb_printf(&b, " %s,", tn ? tn : "0");
        }
        {
            const char *dtn = cty_dyn_drop_thunk_name(e->cw, dyn, payload);

            sb_printf(&b, " %s", dtn ? dtn : "0");
        }
        sb_puts(&b, " };\n");
        cw_printf(e->cw, CW_DATA, "%s", sb_str(&b));
        sb_free(&b);
    }
    if (out_var)
        *out_var = var;
    return true;
}

bool emit_dyn_coerce(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirOperand *o;
    const Type *to, *from, *sp, *payload;
    const char *var, *ct, *src, *data;

    if (!e || !e->cw || !dst || !rv)
        return false;
    o = lv_rvalue_op(rv, 0);
    to = em_ty(e, lv_rvalue_ty(rv));
    from = o ? em_ty(e, (const Type *)lv_operand_ty(o)) : NULL;
    if (!o || !to || ty_prune(to)->kind != TY_DYN)
        return vfail(e, "E600-slice: malformed trait-object coercion");
    sp = ty_prune(from);
    while (sp && sp->kind == TY_CONST)
        sp = ty_prune(sp->elem);
    if (!sp || (sp->kind != TY_REF && sp->kind != TY_MUT && sp->kind != TY_OWN))
        return vfail(e, "E600-slice: trait-object coercion from an unsupported source type");
    payload = em_ty(e, sp->elem);
    if (!ensure_vtable(e, to, payload, &var))
        return false;
    ct = em_type_name(e, to);
    src = emitx_operand(e, o);
    if (!ct || !src)
        return vfail(e, "E600-slice: cannot spell trait-object coercion");
    data = sp->kind == TY_REF ? em_fmt(e, "(const void *)(%s)", src)
                              : em_fmt(e, "(void *)(%s)", src);
    em_printf(e, "%s = (%s){ %s, &%s };", emitx_place(e, dst), ct, data, var);
    return true;
}

static int dyn_op_index(const Req *req, const HirDef *opdef) {
    uint32_t i;
    int oi;

    if (!req || !opdef)
        return -1;
    oi = req_op_index(req, opdef->name);
    if (oi >= 0)
        return oi;
    for (i = 0; i < req->nops; i++)
        if (canon((const HirDef *)req->ops[i].def) == canon(opdef))
            return (int)i;
    return -1;
}

/* The C call expression for a protocol operation dispatched through a
   trait object (RQ_DYN): read the object's vtable pointer and call the
   operation's slot with the erased data pointer plus the explicit args. */
const char *emit_dyn_op_call(struct Mono *m, Emit *e, const SirCall *c,
                             const struct HirDef *opdef, const Type *dyn) {
    GenCtx *g = emit_gen(e);
    const Req *req = NULL;
    const ReqOp *op;
    ReqId rid;
    int oi;
    const char *vt, *rex, *first;
    uint32_t n, k;
    Arena *a;
    Sb b;
    char *out;

    (void)m;
    if (!e || !e->cw || !c || !opdef || !g || !dyn)
        return NULL;
    dyn = ty_prune(dyn);
    if (!dyn || dyn->kind != TY_DYN)
        return NULL;
    rid = req_for_dyn(e, dyn, &req);
    if (!rid || !req)
        return (vfail(e, "E600-slice: trait-object call protocol is not collected"), (const char *)NULL);
    oi = dyn_op_index(req, opdef);
    if (oi < 0 || (uint32_t)oi >= req->nops)
        return (vfail(e, "E600-slice: trait-object call has no matching operation"), (const char *)NULL);
    op = &req->ops[oi];
    if (!ensure_vtable_type(e, dyn, req))
        return NULL;
    vt = cty_vtable_name(e->cw, dyn);
    if (!vt)
        return (vfail(e, "E600-slice: trait-object vtable type has no name"), (const char *)NULL);
    n = lv_call_nargs(c);
    if (n == 0)
        return (vfail(e, "E600-slice: trait-object call has no receiver"), (const char *)NULL);
    rex = emitx_operand(e, lv_call_arg(c, 0));
    if (!rex)
        return (vfail(e, "E600-slice: trait-object receiver is not lowerable"), (const char *)NULL);
    first = em_fmt(e, "(%s)((%s).data)",
                   op->self == SELF_REF ? "const void *" : "void *", rex);
    sb_init(&b);
    sb_printf(&b, "((%s).vt->o%d)(%s", rex, oi, first);
    for (k = 1; k < n; k++) {
        const char *arg = emitx_operand(e, lv_call_arg(c, k));

        if (!arg) {
            sb_free(&b);
            return (vfail(e, "E600-slice: trait-object call argument is not lowerable"), (const char *)NULL);
        }
        sb_printf(&b, ", %s", arg);
    }
    sb_putc(&b, ')');
    a = e->a ? e->a : cw_arena(e->cw);
    out = a ? (char *)arena_strndup(a, sb_str(&b), sb_len(&b)) : NULL;
    sb_free(&b);
    return out;
}

void emit_vtable_type_for_dyn(Emit *e, const Type *dyn) {
    const Req *req = NULL;

    if (!e || !dyn || dyn->kind != TY_DYN)
        return;
    if (req_for_dyn(e, dyn, &req) && req)
        (void)ensure_vtable_type(e, dyn, req);
}
