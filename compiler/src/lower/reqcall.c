#include "lower/emit_int.h"
#include "lower/mono.h"
#include "lower/vtable.h"
#include "sema/tc.h"
#include "sema/tyops.h"
#include "sema/reqs.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "base/codes.h"
#include "base/strbuf.h"
#include "lower/cconst.h"
#include "lower/chelp.h"
#include "syntax/ast.h"

/* requirement dispatch at monomorphisation (D14, Requirement 37).

   mono_reqcall returns the C call expression for a requirement-operation
   call, or NULL when the call is not a requirement operation. An empty
   string means the lowering emitted its statement itself (Drop glue). */

static const char *fmt_arena(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    int n;
    char *out;
    Arena *a = e && e->a ? e->a : (e && e->cw ? cw_arena(e->cw) : NULL);

    if (!a)
        return NULL;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return NULL;
    }
    out = arena_alloc(a, (size_t)n + 1);
    vsnprintf(out, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    return out;
}

static IntKind int_kind_of(const Type *t) {
    if (!t || t->kind != TY_PRIM)
        return IK_COUNT;
    switch ((PrimKind)t->prim) {
    case P_I8: return IK_I8;
    case P_I16: return IK_I16;
    case P_I32: return IK_I32;
    case P_I64: return IK_I64;
    case P_U8: return IK_U8;
    case P_U16: return IK_U16;
    case P_U32: return IK_U32;
    case P_U64: return IK_U64;
    case P_USIZE: return IK_USIZE;
    case P_ISIZE: return IK_ISIZE;
    case P_CHAR: return IK_CHAR;
    case P_C_CHAR: return IK_C_CHAR;
    case P_C_SCHAR: return IK_C_SCHAR;
    case P_C_UCHAR: return IK_C_UCHAR;
    case P_C_SHORT: return IK_C_SHORT;
    case P_C_USHORT: return IK_C_USHORT;
    case P_C_INT: return IK_C_INT;
    case P_C_UINT: return IK_C_UINT;
    case P_C_LONG: return IK_C_LONG;
    case P_C_ULONG: return IK_C_ULONG;
    case P_C_LLONG: return IK_C_LLONG;
    case P_C_ULLONG: return IK_C_ULLONG;
    case P_C_SSIZE: return IK_C_SSIZE;
    default: return IK_COUNT;
    }
}

static const Type *mono_t(Mono *m, const Type *t) {
    if (m && t)
        t = mono_ty(m, t);
    return t;
}

static const char *req_sym_text(Emit *e, Sym s) {
    const TyCtx *tc = NULL;

    if (!s)
        return "";
    if (e) {
        if (e->tctx)
            tc = e->tctx;
        else if (e->sema_tc && e->sema_tc->tctx)
            tc = e->sema_tc->tctx;
        else if (e->cw)
            tc = cw_tyctx(e->cw);
    }
    return tc ? tyctx_sym_str(tc, s) : intern_str_any(s);
}

static const char *loc_file(Emit *e, Pos p, unsigned *line, unsigned *col) {
    const char *file = NULL;

    if (e && e->cw) {
        cw_pos_loc(e->cw, p, &file, line, col);
        if (!file)
            file = "";
        return cstr_bytes(e->cw, (const uint8_t *)file, strlen(file));
    }
    *line = 1;
    *col = 1;
    return "\"\"";
}

static uint32_t req_of_op(GenCtx *g, const HirDef *opdef, int *opi) {
    const HirDef *reqd;
    ReqId rid;
    uint32_t i, j;

    *opi = -1;
    if (!g || !opdef)
        return 0;
    opdef = genh_canon_def(opdef);
    reqd = opdef->parent && opdef->parent->kind == DK_REQ ? opdef->parent : NULL;
    reqd = reqd ? genh_canon_def(reqd) : NULL;
    if (reqd) {
        rid = req_by_decl(g, reqd);
        if (rid) {
            const Req *r = req_get(g, rid);

            *opi = r ? req_op_index(r, opdef->name) : -1;
            return rid;
        }
    }
    for (i = 1; i <= req_count(g); i++) {
        const Req *r = req_get(g, i);

        if (!r)
            continue;
        if (r->def == reqd || (!reqd && opdef->name && r->name == opdef->name)) {
            /* prefer an operation pointer match */
            for (j = 0; j < r->nops; j++)
                if (r->ops[j].def == opdef) {
                    *opi = (int)j;
                    return i;
                }
        }
        for (j = 0; j < r->nops; j++)
            if (r->ops[j].def == opdef) {
                *opi = (int)j;
                return i;
            }
    }
    return 0;
}

static const Type *val_type(const Type *t) {
    if (t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_PTR))
        return t->elem;
    return t;
}

static bool operand_is_indirect(const SirOperand *o) {
    const Type *t = o ? lv_operand_ty(o) : NULL;

    return t && (t->kind == TY_REF || t->kind == TY_MUT || t->kind == TY_PTR);
}

static const char *operand_val(Emit *e, const SirOperand *o) {
    const char *ex = emitx_operand(e, o);

    if (!ex)
        return "0";
    if (operand_is_indirect(o))
        return fmt_arena(e, "(*%s)", ex);
    return ex;
}

static bool binop_of(PreludeReq pr, const char *op, uint32_t *bo) {
    if (!op)
        return false;
    switch (pr) {
    case PR_ADD:
        if (strcmp(op, "add") == 0) { *bo = BIN_ADD; return true; }
        break;
    case PR_SUB:
        if (strcmp(op, "sub") == 0) { *bo = BIN_SUB; return true; }
        break;
    case PR_MUL:
        if (strcmp(op, "mul") == 0) { *bo = BIN_MUL; return true; }
        break;
    case PR_DIV:
        if (strcmp(op, "div") == 0) { *bo = BIN_DIV; return true; }
        break;
    case PR_REM:
        if (strcmp(op, "rem") == 0) { *bo = BIN_REM; return true; }
        break;
    case PR_PARTIAL_EQ:
    case PR_EQ:
        if (strcmp(op, "equals") == 0 || strcmp(op, "eq") == 0) {
            *bo = BIN_EQ;
            return true;
        }
        break;
    case PR_PARTIAL_ORD:
    case PR_ORD:
        if (strcmp(op, "lt") == 0) { *bo = BIN_LT; return true; }
        if (strcmp(op, "le") == 0) { *bo = BIN_LE; return true; }
        break;
    default:
        break;
    }
    return false;
}

static bool binop_of_fnname(const char *fn, uint32_t *bo) {
    static const struct { const char *suf; uint32_t op; } tab[] = {
        { "_equals", BIN_EQ }, { "_lt", BIN_LT }, { "_le", BIN_LE },
        { "_add", BIN_ADD }, { "_sub", BIN_SUB }, { "_mul", BIN_MUL },
        { "_div", BIN_DIV }, { "_rem", BIN_REM }
    };
    size_t i;

    if (!fn)
        return false;
    for (i = 0; i < sizeof tab / sizeof tab[0]; i++) {
        size_t n = strlen(tab[i].suf);

        if (strlen(fn) > n && strcmp(fn + strlen(fn) - n, tab[i].suf) == 0) {
            *bo = tab[i].op;
            return true;
        }
    }
    return false;
}


static const char *build_binop(Emit *e, const SirCall *c, uint32_t bo) {
    const SirOperand *oa = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    const SirOperand *ob = lv_call_nargs(c) > 1 ? lv_call_arg(c, 1) : NULL;
    const Type *at = oa ? val_type(mono_t(e->mono, lv_operand_ty(oa))) : NULL;
    const char *l = operand_val(e, oa);
    const char *r = operand_val(e, ob);
    const char *op;
    Pos pos = lv_origin_pos(lv_term_origin(c));

    switch (bo) {
    case BIN_ADD: op = "+"; break;
    case BIN_SUB: op = "-"; break;
    case BIN_MUL: op = "*"; break;
    case BIN_DIV: op = "/"; break;
    case BIN_REM: op = "%"; break;
    case BIN_EQ: op = "=="; break;
    case BIN_LT: op = "<"; break;
    case BIN_LE: op = "<="; break;
    default: return NULL;
    }
    if (!l || !r)
        return NULL;
    if (at && at->kind == TY_STR && bo == BIN_EQ) {
        cw_include(e->cw, "string.h", true);
        if (cw_once(e->cw, "sc_str_eq_h"))
            cw_printf(e->cw, CW_HELPERS,
                      "static inline bool sc_str_eq_h(sc_str a, sc_str b) {\n"
                      "    return a.len == b.len && (a.len == 0 || memcmp(a.ptr, b.ptr, a.len) == 0);\n"
                      "}\n");
        return fmt_arena(e, "sc_str_eq_h(%s, %s)", l, r);
    }
    if (at && at->kind == TY_PRIM) {
        IntKind ik = int_kind_of(at);

        if (ik != IK_COUNT) {
            if (bo == BIN_ADD || bo == BIN_SUB || bo == BIN_MUL) {
                char ch = bo == BIN_ADD ? '+' : bo == BIN_SUB ? '-' : '*';
                const char *w = chelp_wrap(e->cw, ik, ch, l, r);

                return w ? fmt_arena(e, "(%s)", w) : NULL;
            }
            if (bo == BIN_DIV || bo == BIN_REM) {
                const char *helper = chelp_div(e->cw, ik, bo == BIN_REM);
                unsigned line = 1, col = 1;
                const char *fl;

                if (!helper)
                    return NULL;
                fl = loc_file(e, pos, &line, &col);
                return fmt_arena(e, "%s(%s, %s, %s, %u, %u)",
                                 helper, l, r, fl, line, col);
            }
        }
    }
    return fmt_arena(e, "((%s) %s (%s))", l, op, r);
}

static bool is_prelude_intrinsic(const HirDef *fn) {
    if (!fn)
        return false;
    if (fn->flags & DF_INTRINSIC)
        return true;
    if (fn->unit && fn->unit->provided && !lv_fn_body(fn))
        return true;
    return false;
}

static void ensure_bound_typed(Emit *e, const HirDef *fn) {
    if (e && e->sema && fn && !fn->ty &&
        (fn->kind == DK_FN || fn->kind == DK_METHOD ||
         fn->kind == DK_FOREIGN_FN))
        (void)tc_item_type(e->sema, (HirDef *)fn);
}

static bool type_uses_pd(const Type *t, const HirDef *pd) {
    uint32_t i;

    if (!t || !pd)
        return false;
    if (t->kind == TY_PARAM && (const HirDef *)t->decl == pd)
        return true;
    if (t->elem && type_uses_pd(t->elem, pd))
        return true;
    for (i = 0; t->kids && i < t->n; i++)
        if (type_uses_pd(t->kids[i], pd))
            return true;
    return false;
}

/* Infer the bound function's own type arguments from the call's value
   arguments (a requirement operation with its own `H: type`, such as
   `Hash.hash(H, &T, ^H)`, binds a generic bound function `string_hash(H)`). */
static uint32_t infer_bound_fn_targs(Emit *e, Mono *m, const SirCall *c,
                                     const HirDef *fn, const Type **out,
                                     uint32_t cap) {
    Tc *ttc = e ? e->sema_tc : NULL;
    GenCtx *g = e ? e->gen : NULL;
    Arena *ar = e && e->cw ? cw_arena(e->cw) : NULL;
    const Type *ft;
    const HirDef *tp[32];
    uint32_t ntp = 0, i, nargs = lv_call_nargs(c);

    if (!e || !m || !c || !fn || !e->tctx || nargs == 0 || !ar)
        return 0;
    if (!ttc && g)
        ttc = g->tcx;
    for (i = 0; i < fn->as.fn.gen.params.n && ntp < 32; i++) {
        const HirDef *p = fn->as.fn.gen.params.v[i];

        if (p && p->kind == DK_TPARAM)
            tp[ntp++] = p;
    }
    for (i = 0; i < fn->as.fn.params.n && ntp < 32; i++) {
        const HirDef *p = fn->as.fn.params.v[i];

        if (p && p->kind == DK_TPARAM)
            tp[ntp++] = p;
    }
    if (!ntp || ntp > cap)
        return 0;
    ft = lv_def_type(fn);
    if ((!ft || ft->kind != TY_FN) && ttc)
        ft = sema_sig_of(ttc, (HirDef *)fn);
    if (!ft || ft->kind != TY_FN || ft->n < nargs)
        return 0;
    for (i = 0; i < ntp; i++) {
        const HirDef *pd = tp[i];
        uint32_t pj;
        bool found = false;

        for (pj = 0; pj < ft->n && pj < nargs; pj++) {
            const Type *pat = ft->kids[pj];
            const SirOperand *a = lv_call_arg(c, pj);
            const Type *at = a ? mono_t(m, lv_operand_ty(a)) : NULL;
            Subst sb;

            if (!pat || !at || !type_uses_pd(pat, pd))
                continue;
            subst_init(&sb, ar);
            if (ty_match(e->tctx, pat, at, (Decl)pd, &sb)) {
                uint32_t idx = ttc ? ty_param_index(ttc, pd, DK_TPARAM) : 0;
                const TyArg *v = subst_get(&sb, (Decl)pd, idx);

                if (v && v->k == TA_TYPE && v->ty) {
                    out[i] = v->ty;
                    found = true;
                    break;
                }
            }
        }
        if (!found)
            return 0;
    }
    return ntp;
}

static const char *build_direct_call_targs(Emit *e, Mono *m, const SirCall *c,
                                           const HirDef *fn,
                                           const Type *const *sat_ta,
                                           uint32_t sat_nt) {
    const char *name;
    Sb sb;
    uint32_t i, n = lv_call_nargs(c);
    Arena *a = e && e->a ? e->a : (e && e->cw ? cw_arena(e->cw) : NULL);

    if (!fn)
        return NULL;
    ensure_bound_typed(e, fn);
    /* A bound function imported from another unit needs its prototype in
       this translation unit before the direct call the requirement lowers
       to (the ordinary call path emits the same public-import prototype). */
    if (e)
        (void)emit_pub_import_proto(e, fn);
    if (m && lv_fn_needs_mono(fn)) {
        const Type *const *use_ta = sat_ta;
        uint32_t use_nt = sat_nt;
        const Type **ta = NULL;

        if (sat_nt && lv_call_ntargs(c) && a) {
            uint32_t nt = lv_call_ntargs(c), k;

            ta = arena_alloc(a, (sat_nt + nt) * sizeof *ta);
            for (k = 0; k < sat_nt; k++)
                ta[k] = sat_ta[k];
            for (k = 0; k < nt; k++)
                ta[sat_nt + k] = mono_t(m, lv_call_targ(c, k));
            use_ta = ta;
            use_nt = sat_nt + nt;
        } else if (!use_nt) {
            uint32_t nt = lv_call_ntargs(c), k;

            if (nt && a) {
                ta = arena_alloc(a, nt * sizeof *ta);
                for (k = 0; k < nt; k++)
                    ta[k] = mono_t(m, lv_call_targ(c, k));
                use_ta = ta;
                use_nt = nt;
            } else {
                const Type *inferred[16];
                uint32_t ni = infer_bound_fn_targs(e, m, c, fn, inferred, 16);

                if (ni && a) {
                    ta = arena_alloc(a, ni * sizeof *ta);
                    for (k = 0; k < ni; k++)
                        ta[k] = inferred[k];
                    use_ta = ta;
                    use_nt = ni;
                }
            }
        }
        {
            const Inst *in = mono_request(m, fn, use_ta, use_nt, NULL, 0);

            name = in ? name_inst(e, in) : name_def(e, fn);
        }
    } else {
        if (e && fn->unit != e->hu && (fn->flags & DF_PUB))
            (void)emit_pub_import_proto(e, fn);
        name = name_def(e, fn);
    }
    if (!name || !*name)
        return NULL;
    if (!lv_fn_needs_mono(fn))
        (void)emit_import_proto(e, fn);
    sb_init(&sb);
    sb_puts(&sb, name);
    sb_putc(&sb, '(');
    for (i = 0; i < n; i++) {
        const char *ex = emitx_operand(e, lv_call_arg(c, i));

        if (i)
            sb_puts(&sb, ", ");
        sb_puts(&sb, ex ? ex : "0");
    }
    sb_putc(&sb, ')');
    {
        char *out = a ? arena_strndup(a, sb_str(&sb), sb.n) : NULL;

        sb_free(&sb);
        if (out)
            sumry_note_call(e, name);
        return out;
    }
}

static uint32_t sat_mono_targs(const Resolution *res, const Type **out,
                               uint32_t cap) {
    const Sat *sat = res ? res->sat : NULL;
    uint32_t i, n = 0;

    if (!sat || !sat->gen.nparams)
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

/* Infer the requirement's own type arguments from the value arguments of a
   requirement-operation call. The explicit leading type arguments of
   `R.op(T,...)` bind the operation's own generic parameters, not `R`'s; the
   requirement tuple is matched from the operation's parameter patterns with
   the operation's own parameters substituted first (rules.md H.4). */
static uint32_t infer_req_targs(Emit *e, Mono *m, const SirCall *c,
                                const Req *req, const ReqOp *op,
                                const Type **out, uint32_t cap) {
    Arena *ar = e && e->cw ? cw_arena(e->cw) : NULL;
    Subst opsb, reqsb;
    uint32_t i, pj, ti = 0, nr = 0, nargs = lv_call_nargs(c);
    const Type *sig = op ? op->sig : NULL;

    if (!e || !e->tctx || !ar || !req || !op || !sig || sig->kind != TY_FN)
        return 0;
    if (!nargs || !req->gen.nparams)
        return 0;
    subst_init(&opsb, ar);
    {
        uint32_t own_t = 0, off;

        for (i = 0; i < op->gen.nparams; i++)
            if (op->gen.params[i].kind == GP_TYPE)
                own_t++;
        off = lv_call_ntargs(c) > own_t ? lv_call_ntargs(c) - own_t : 0;
        for (i = 0; i < op->gen.nparams; i++) {
            const GParam *gp = &op->gen.params[i];
            TyArg v;

            if (gp->kind != GP_TYPE)
                continue;
            if (off + ti >= lv_call_ntargs(c))
                break;
            memset(&v, 0, sizeof v);
            v.k = TA_TYPE;
            v.ty = mono_t(m, lv_call_targ(c, off + ti++));
            subst_bind(&opsb, op->gen.owner, i, v);
        }
    }
    subst_init(&reqsb, ar);
    for (pj = 0; pj < sig->n && pj < nargs; pj++) {
        const Type *pat = sig->kids[pj];
        const SirOperand *arg = lv_call_arg(c, pj);
        const Type *at = arg ? mono_t(m, lv_operand_ty(arg)) : NULL;

        if (!pat || !at)
            continue;
        pat = ty_apply(e->tctx, pat, &opsb);
        if (!pat)
            continue;
        (void)ty_match(e->tctx, pat, at, (Decl)req->def, &reqsb);
    }
    {
        /* A type parameter that appears only in the result (TryFrom's T and E)
           is filled by matching the operation's result pattern against the
           destination type. */
        const Type *ret = sig->elem ? ty_apply(e->tctx, sig->elem, &opsb) : NULL;
        const Type *dst = emitx_place_type(e, lv_call_dest(c));

        if (ret && dst)
            (void)ty_match(e->tctx, ret, ty_prune(dst), (Decl)req->def, &reqsb);
    }
    for (i = 0; i < req->gen.nparams; i++) {
        const GParam *gp = &req->gen.params[i];
        const TyArg *v;

        if (gp->kind != GP_TYPE)
            continue;
        if (nr >= cap)
            return 0;
        v = subst_get(&reqsb, (Decl)req->def, i);
        if (!v || v->k != TA_TYPE || !v->ty)
            return 0;
        out[nr++] = v->ty;
    }
    return nr;
}

static const char *emit_drop_req(Mono *m, Emit *e, const SirCall *c,
                                 const Type *const *ra, uint32_t nra) {
    const Type *target = nra ? ra[0] : NULL;
    const SirOperand *arg = lv_call_nargs(c) > 0 ? lv_call_arg(c, 0) : NULL;
    const char *ex;

    (void)m;
    if (!target || !e || !e->cw)
        return NULL;
    if (!arg)
        return "";
    ex = emitx_operand(e, arg);
    if (!ex)
        return "";
    if (operand_is_indirect(arg))
        emit_drop(e, (Type *)target, fmt_arena(e, "(*%s)", ex));
    else
        emit_drop(e, (Type *)target, ex);
    return "";
}

const char *mono_reqcall(Mono *m, Emit *e, const SirCall *c) {
    const SirCallee *cal;
    const HirDef *opdef;
    GenCtx *g;
    const Env *env;
    ReqId rid;
    int opi = -1;
    const Req *req;
    const Type *rtargs[16];
    uint32_t nra = 0, i;
    Resolution res;
    PreludeReq pr;
    uint32_t bo = 0;
    const char *opname;

    if (!e || !c)
        return NULL;
    cal = lv_call_callee(c);
    opdef = lv_callee_def(cal);
    if (!opdef || opdef->kind != DK_REQ_OP)
        return NULL;
    g = e->gen ? e->gen : (e->o ? e->o->gen : NULL);
    if (!g) {
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: requirement call without a GenCtx */\n");
        return "";
    }
    rid = req_of_op(g, opdef, &opi);
    req = req_get(g, rid);
    if (!rid || !req) {
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: requirement operation '%s' has no collected requirement */\n",
                  req_sym_text(e, opdef->name));
        e->failed = true;
        return "";
    }
    if (lv_call_nargs(c) > 0) {
        const SirOperand *r0 = lv_call_arg(c, 0);
        const Type *recvty = r0 ? mono_t(m ? m : e->mono, lv_operand_ty(r0))
                                : NULL;

        if (recvty && ty_prune(recvty)->kind == TY_DYN)
            return emit_dyn_op_call(m, e, c, opdef, ty_prune(recvty));
    }
    nra = 0;
    {
        uint32_t nr = infer_req_targs(e, m ? m : e->mono, c, req,
                                      &req->ops[opi >= 0 ? (uint32_t)opi : 0],
                                      rtargs,
                                      (uint32_t)(sizeof rtargs / sizeof rtargs[0]));

        if (nr)
            nra = nr;
    }
    if (nra == 0 && lv_call_ntargs(c) > 0) {
        uint32_t k, nt = lv_call_ntargs(c);

        if (nt > sizeof rtargs / sizeof rtargs[0])
            nt = (uint32_t)(sizeof rtargs / sizeof rtargs[0]);
        for (k = 0; k < nt; k++)
            rtargs[k] = mono_t(m ? m : e->mono, lv_call_targ(c, k));
        nra = nt;
    }
    if (nra == 0 && req->gen.nparams == 1 && lv_call_nargs(c) > 0) {
        const SirOperand *a0 = lv_call_arg(c, 0);
        const Type *rt = a0 ? mono_t(m ? m : e->mono, a0->ty) : NULL;

        if (rt && (rt->kind == TY_REF || rt->kind == TY_MUT ||
                   rt->kind == TY_OWN || rt->kind == TY_GC) &&
            rt->elem)
            rt = rt->elem;
        if (rt) {
            rtargs[0] = rt;
            nra = 1;
        }
    }
    if (nra == 0 && req->gen.nparams) {
        /* fall back to the requirement parameters' pattern? Without type
           arguments the call cannot be resolved; leave a comment. */
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: requirement call '%s' has no type arguments */\n",
                  req_sym_text(e, opdef->name));
        e->failed = true;
        return "";
    }
    env = e->fn ? env_of(g, e->fn) : gen_env(g);
    if (!env)
        env = gen_env(g);
    res = req_resolve(g, env, rid, (const Type *const *)rtargs, nra, RM_STRICT);
    pr = req_prelude_of(g, rid);
    opname = req_sym_text(e, opdef->name);

    if (pr == PR_DROP && (res.kind == RES_FOUND || res.kind == RES_BUILTIN ||
                          res.kind == RES_ASSUMED)) {
        return emit_drop_req(m ? m : e->mono, e, c, (const Type *const *)rtargs, nra);
    }

    if (res.kind == RES_BUILTIN) {
        if (binop_of(pr, opname, &bo)) {
            const char *ex = build_binop(e, c, bo);

            if (ex)
                return ex;
        }
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: built-in requirement '%s.%s' not lowered */\n",
                  req_sym_text(e, req->name), opname);
        e->failed = true;
        return "";
    }
    if (res.kind == RES_FOUND && res.sat) {
        const Sat *sat = res.sat;
        const HirDef *bound = NULL;

        for (i = 0; i < sat->nbinds; i++) {
            if ((int)sat->binds[i].op == opi) {
                bound = (const HirDef *)sat->binds[i].fn;
                break;
            }
        }
        if (!bound && opi < 0 && sat->nbinds == 1)
            bound = (const HirDef *)sat->binds[0].fn;
        if (bound && is_prelude_intrinsic(bound)) {
            if (binop_of(pr, opname, &bo) ||
                binop_of_fnname(req_sym_text(e, bound->name), &bo)) {
                const char *ex = build_binop(e, c, bo);

                if (ex)
                    return ex;
            }
            cw_printf(e->cw, CW_FUNCS,
                      "/* E600-slice: intrinsic bound function '%s' of '%s.%s' not lowered */\n",
                      req_sym_text(e, bound->name), req_sym_text(e, req->name),
                      opname);
            e->failed = true;
            return "";
        }
        if (bound) {
            const Type *sta[16];
            uint32_t nsta = sat_mono_targs(&res, sta, 16);
            const char *ex = build_direct_call_targs(e, m ? m : e->mono, c,
                                                     bound, sta, nsta);

            if (ex)
                return ex;
        }
        /* A built-in satisfaction may be recorded with no bound function
           (for an operation-free requirement or an environment answer); try
           the operator by requirement/op name as the last built-in step. */
        if (binop_of(pr, opname, &bo)) {
            const char *ex = build_binop(e, c, bo);

            if (ex)
                return ex;
        }
        cw_printf(e->cw, CW_FUNCS,
                  "/* E600-slice: requirement '%s.%s' resolved without a bound function */\n",
                  req_sym_text(e, req->name), opname);
        e->failed = true;
        return "";
    }
    /* RES_ASSUMED / RES_NONE / RES_WHERE_FAILED: an internal error at this
       point (generics already checked the generic body). */
    cw_printf(e->cw, CW_FUNCS,
              "/* E600-slice: requirement resolution failed for '%s.%s' (kind %d) */\n",
              req_sym_text(e, req->name), opname, (int)res.kind);
    e->failed = true;
    return "";
}
