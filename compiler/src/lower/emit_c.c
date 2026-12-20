/* ==========================================================================
 * M6c1 c40: the SIR emitter's per-unit context (Emit) and the entry points
 * shared by the per-kind emitters.
 *
 * The c26-c35 files already own the closed-kind statement, terminator and
 * rvalue switches (emit_sir_stmt.c, emit_term.c, emit_call.c).  This file
 * provides their missing targets and the public helpers a driver or a later
 * intrinsic emitter calls: emit_printf, emit_rv_other/emit_rv_closure and the
 * drop statement.  emit_type_name lives beside the cty_* type layer in
 * ctype.c (c12); it is declared here in emit.h/lower.h and defined once.
 * ========================================================================== */

#include "lower/emit_int.h"
#include "lower/closure.h"
#include "lower/mono.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "check/check.h"
#include "sema/generics.h"
#include "sema/reqs.h"

/* ---- unit context ---- */

void emit_unit_ctx_init(Emit *e, const LowerOpts *o, const SirUnit *u,
                        Arena *a, Cw *cw, Cw *strict_cw, Diags *d,
                        const LayoutModel *model) {
    const HirUnit *hu = u ? lv_s_unit_hir(u) : NULL;
    GenCtx *g = NULL;
    TyCtx *tc = NULL;
    const char *disp = o ? o->display_path : NULL;

    if (!e)
        return;
    memset(e, 0, sizeof *e);
    e->a = a;
    e->arena = a;
    e->o = o;
    e->opts = o;
    e->d = d;
    e->u = u;
    e->unit = u;
    e->hu = hu;
    e->cw = cw;
    e->cw_main = cw;
    e->strict_cw = strict_cw;
    e->cw_strict = strict_cw;
    e->model = model;
    if (o) {
        e->cfg = o->cfg;
        e->cc = o->cc;
        e->line_directives = o->line_directives;
        e->test_mode = o->test_mode;
        e->bounds_checks = o->bounds_checks;
        e->discharged = o->discharged;
        e->discharged_cx = o->discharged_cx;
        e->chk = o->chk;
        g = o->gen ? o->gen : (o->chk ? o->chk->gen : NULL);
        e->gen = g;
        if (o->chk && o->chk->tc)
            tc = o->chk->tc;
        else if (g)
            tc = g->tc;
    }
    e->tc = tc;
    e->tctx = tc;
    if (g && g->tcx) {
        e->sema_tc = g->tcx;
        if (!e->sema)
            e->sema = g->tcx->sema;
    }
    if (!e->sema && o && o->chk)
        e->sema = o->chk->sema;
    if (!disp && hu && hu->mod)
        disp = (hu->mod->rel && hu->mod->rel[0]) ? hu->mod->rel
                                                 : hu->mod->path;
    e->display_path = disp ? disp : "<input>";
    e->mono = o ? mono_new(a, o) : NULL;
    if (e->mono && tc)
        mono_set_tyctx(e->mono, tc);
    e->mg = a ? mg_new(a) : NULL;
    e->hdr = a ? nameset_new(a) : NULL;
    e->sum = a ? summary_new(a) : NULL;
    e->restrict_off = false;
}

void emit_unit_ctx_done(Emit *e) {
    if (!e)
        return;
    /* Every allocation belongs to the caller's arena.  Clear the pointers to
       the writers' active state so a caller cannot mistake the context for a
       live one after the lower_unit call returns. */
    e->cw = NULL;
    e->cw_main = NULL;
    e->strict_cw = NULL;
    e->cw_strict = NULL;
    e->body = NULL;
    e->fn = NULL;
    e->indent = 0;
}

/* ---- public output entry points ---- */

void emit_printf(Emit *e, const char *fmt, ...) {
    va_list ap, ap2;
    int n;
    char *buf;
    Arena *a;
    size_t k, i;
    char pad[64];

    if (!e || !e->cw || !fmt)
        return;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0) {
        va_end(ap2);
        return;
    }
    a = e->a ? e->a : cw_arena(e->cw);
    buf = a ? arena_alloc(a, (size_t)n + 1) : NULL;
    if (!buf) {
        va_end(ap2);
        return;
    }
    vsnprintf(buf, (size_t)n + 1, fmt, ap2);
    va_end(ap2);
    if (e->org)
        cw_line(e->cw, CW_FUNCS, lv_origin_pos(e->org));
    k = e->indent ? (size_t)e->indent * 4u : 0u;
    if (k >= sizeof pad)
        k = sizeof pad - 1;
    for (i = 0; i < k; i++)
        pad[i] = ' ';
    pad[k] = 0;
    cw_printf(e->cw, CW_FUNCS, "%s%s\n", pad, buf);
}

/* Emit a call to the user Drop(T) satisfaction bound function for `ty` on
   the C place `place` (an address for the mutable receiver).  Returns true
   when a satisfaction was found and the call emitted. */
static bool emit_drop_sat(Emit *e, const Type *ty, const char *place) {
    ReqId rid;

    if (!e || !e->gen || !ty || !place)
        return false;
    rid = req_known(e->gen, PR_DROP);
    if (!rid)
        return false;
    {
        const Env *env = e->fn ? env_of(e->gen, e->fn) : gen_env(e->gen);
        Resolution res;
        const Sat *sat;
        const Req *req;
        const HirDef *bound = NULL;
        int opi;
        uint32_t i;

        if (!env)
            env = gen_env(e->gen);
        res = req_resolve(e->gen, env, rid, &ty, 1, RM_STRICT);
        if (res.kind != RES_FOUND || !res.sat)
            return false;
        sat = res.sat;
        req = req_get(e->gen, rid);
        opi = req && req->nops ? 0 : -1;
        for (i = 0; i < sat->nbinds; i++) {
            if (opi < 0 || (int)sat->binds[i].op == opi) {
                bound = (const HirDef *)sat->binds[i].fn;
                break;
            }
        }
        if (!bound)
            return false;
        {
            const char *cname = NULL;

            if (e->mono && lv_fn_needs_mono(bound)) {
                const Type *sta[16];
                uint32_t nsta = 0;

                for (i = 0; i < sat->gen.nparams && nsta < 16; i++) {
                    const TyArg *ta;

                    if (sat->gen.params[i].kind != GP_TYPE)
                        continue;
                    ta = subst_get(&res.sb, sat->def, i);
                    if (!ta && sat->gen.owner && sat->gen.owner != sat->def)
                        ta = subst_get(&res.sb, sat->gen.owner, i);
                    if (ta && ta->k == TA_TYPE && ta->ty)
                        sta[nsta++] = ta->ty;
                    else {
                        nsta = 0;
                        break;
                    }
                }
                {
                    const Inst *in = mono_request(e->mono, bound, sta, nsta, NULL, 0);

                    cname = in ? name_inst(e, in) : name_def(e, bound);
                }
            } else {
                cname = name_def(e, bound);
            }
            if (!cname || !cname[0])
                return false;
            (void)emit_import_proto(e, bound);
            sumry_note_call(e, cname);
            cw_printf(e->cw, CW_FUNCS, "%s(&(%s));\n", cname, place);
            return true;
        }
    }
}

void emit_drop(Emit *e, Type *t, const char *place) {
    const Type *ty = t;

    if (!e || !e->cw || !t || !place || !place[0])
        return;
    if (e->mono)
        ty = mono_ty(e->mono, ty);
    if (ty) {
        switch (ty->kind) {
        case TY_PRIM:
        case TY_PTR:
        case TY_REF:
        case TY_MUT:
        case TY_FN:
        case TY_PARAM:
        case TY_ERR:
            return;
        default:
            break;
        }
    }
    if (ty && ty->kind == TY_OWN && ty->elem && ty->elem->kind == TY_FN) {
        em_printf(e, "if ((%s).drop && (%s).env) { (%s).drop((%s).env); }",
                  place, place, place, place);
        return;
    }
    if (ty && ty->kind == TY_DYN && (uint8_t)(ty->aux & 3u) == (uint8_t)DYN_OWN) {
        em_printf(e,
                  "if ((%s).vt && (%s).vt->drop) { (%s).vt->drop((%s).data); }",
                  place, place, place, place);
        return;
    }
    if (ty && ty->kind == TY_OWN && ty->elem) {
        /* `own(T)` releases the pointee (its user Drop, if any) and then the
           heap shell allocated by box/box_zeroed. */
        const Type *elem = ty->elem;
        char *pointee = em_fmt(e, "(*%s)", place);

        if (e->mono)
            elem = mono_ty(e->mono, elem);
        if (elem && elem->kind == TY_ADT)
            (void)emit_drop_sat(e, elem, pointee);
        cw_include(e->cw, "stdlib.h", true);
        em_printf(e, "free((void *)(%s));", place);
        return;
    }
    /* Resolve user Drop(T) satisfaction (Q77 / §9.8) and call its bound
       function with a mutable borrow of the place. */
    if (ty && ty->kind == TY_ADT) {
        if (emit_drop_sat(e, ty, place))
            return;
    }
    /* The remaining drop glue bodies are supplied by M6c2's glue emitter. */
    cw_printf(e->cw, CW_FUNCS, "(void)0; /* drop */\n");
}

/* ---- rvalue fallbacks ---- */

static bool emit_rv_discr(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const SirPlace *p = lv_rvalue_place(rv);
    const Type *rt, *sty;
    const char *ct, *dname, *pex;

    if (!e || !e->cw || !dst || !rv || !p)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    sty = emit_place_type(e, p);
    ct = rt ? em_type_name(e, rt) : NULL;
    pex = emit_place_text(e, p);
    dname = emit_place_text(e, dst);
    if (!ct || !pex || !dname)
        return false;
    if (sty && sty->kind == TY_ADT && !em_is_plain_enum(e, sty))
        em_printf(e, "%s = ((%s)((%s).tag));", dname, ct, pex);
    else
        em_printf(e, "%s = ((%s)(%s));", dname, ct, pex);
    return true;
}

static bool emit_rv_box(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rt, *pointee;
    const char *ct, *dname, *val;
    const SirOperand *op;
    unsigned line = 1, col = 1;
    uint32_t n;
    bool zeroed;

    if (!e || !e->cw || !dst || !rv)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    if (!rt || rt->kind != TY_OWN || !rt->elem)
        return false;
    pointee = rt->elem;
    ct = em_type_name(e, rt);
    if (!ct)
        return false;
    dname = emit_place_text(e, dst);
    if (!dname)
        return false;
    zeroed = lv_rvalue_sub(rv) == (uint8_t)IN_BOX_ZEROED;
    op = lv_rvalue_nops(rv) > 0 ? lv_rvalue_op(rv, 0) : NULL;
    val = (!zeroed && op) ? emit_operand_text(e, op) : NULL;
    if (!zeroed && !val)
        return false;
    (void)pointee;
    cw_include(e->cw, "stdlib.h", true);
    cw_include(e->cw, "safec_trap.h", false);
    em_line_col(e, &line, &col);
    n = e->ntmp++;
    em_printf(e, "{");
    em_printf(e, "%s sc_bx%u = (%s)calloc(1, sizeof(*sc_bx%u));", ct, n, ct, n);
    em_printf(e, "if (sc_bx%u == 0) sc_trap(%s, %uu, %uu, SC_TRAP_ALLOC);",
              n, em_file(e), line, col);
    if (!zeroed)
        em_printf(e, "*sc_bx%u = %s;", n, val);
    em_printf(e, "%s = sc_bx%u;", dname, n);
    em_printf(e, "}");
    return true;
}

static const char *closure_parent_cname(Emit *e) {
    if (!e)
        return "fn";
    if (e->inst) {
        const char *n = name_inst(e, e->inst);

        if (n && n[0])
            return n;
    }
    if (e->fn) {
        const char *n = name_def(e, e->fn);

        if (n && n[0])
            return n;
    }
    return "fn";
}

const char *emit_closure_cname(Emit *e, const char *parent_cname, uint32_t ci) {
    return em_fmt(e, "sc_cl_%s_c%u",
                  (parent_cname && parent_cname[0]) ? parent_cname : "fn", ci);
}

const char *emit_closure_env_name(Emit *e, const char *parent_cname, uint32_t ci) {
    return em_fmt(e, "sc_clenv_%s_c%u",
                  (parent_cname && parent_cname[0]) ? parent_cname : "fn", ci);
}

uint32_t emit_closure_upvar_count(const SirBody *cb) {
    uint32_t i, n = 0;

    if (!cb || !cb->locals)
        return 0;
    for (i = 0; i < cb->nlocals; i++)
        if (cb->locals[i].flags & LF_UPVAR)
            n++;
    return n;
}

bool emit_closure_needs_env_param(const SirBody *parent, uint32_t ci,
                                  const SirBody *cb) {
    uint32_t bi, si;

    if (emit_closure_upvar_count(cb) > 0)
        return true;
    if (!parent || !parent->blocks)
        return false;
    for (bi = 0; bi < parent->nblocks; bi++) {
        for (si = 0; si < parent->blocks[bi].nstmt; si++) {
            const SirStmt *st = &parent->blocks[bi].stmt[si];
            const Type *t;

            if (st->kind != ST_ASSIGN || st->u.assign.rv.kind != RV_CLOSURE ||
                st->u.assign.rv.closure != ci)
                continue;
            t = st->u.assign.rv.ty ? ty_prune(st->u.assign.rv.ty) : NULL;
            if (t && (t->kind == TY_REF || t->kind == TY_MUT ||
                      t->kind == TY_OWN || t->kind == TY_GC))
                return true;
        }
    }
    return false;
}

const char *emit_closure_ensure_env(Emit *e, const SirBody *cb,
                                    const char *parent_cname, uint32_t ci) {
    const char *ename;
    uint32_t i, k = 0;

    if (!e || !e->cw || !cb)
        return NULL;
    if (emit_closure_upvar_count(cb) == 0)
        return NULL;
    ename = emit_closure_env_name(e, parent_cname, ci);
    if (!ename)
        return NULL;
    if (cw_once_shared(e->cw, ename)) {
        Sb sb;

        sb_init(&sb);
        sb_printf(&sb, "typedef struct %s {\n", ename);
        for (i = 0; i < cb->nlocals; i++) {
            char fname[32];
            const Type *ut;
            const char *decl;

            if (!(cb->locals[i].flags & LF_UPVAR))
                continue;
            ut = em_ty(e, cb->locals[i].ty);
            snprintf(fname, sizeof fname, "f%u", k++);
            decl = ut ? em_type_decl(e, ut, fname) : NULL;
            if (decl)
                sb_printf(&sb, "    %s;\n", decl);
        }
        if (k == 0)
            sb_puts(&sb, "    uint8_t _empty;\n");
        sb_printf(&sb, "} %s;\n", ename);
        cw_printf(e->cw, CW_TYPES, "%s", sb_str(&sb));
        sb_free(&sb);
    }
    return ename;
}

bool emit_rv_closure(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const char *dname, *pcn, *cname;
    const Type *ty;
    uint32_t ci, i;
    const SirBody *cb;

    if (!e || !e->cw || !e->body || !dst || !rv)
        return false;
    ci = rv->closure;
    if (ci >= e->body->nclosures || !e->body->closures ||
        !e->body->closures[ci])
        return false;
    cb = e->body->closures[ci];
    dname = emit_place_text(e, dst);
    ty = em_ty(e, lv_rvalue_ty(rv));
    pcn = closure_parent_cname(e);
    cname = emit_closure_cname(e, pcn, ci);
    if (!dname || !cname)
        return false;
    if (ty && ty->kind == TY_FN) {
        em_printf(e, "%s = %s;", dname, cname);
        return true;
    }
    if (ty && (ty->kind == TY_REF || ty->kind == TY_MUT) &&
        ty->elem && ty->elem->kind == TY_FN) {
        const char *cty = em_type_name(e, ty);
        const char *ename = emit_closure_ensure_env(e, cb, pcn, ci);
        char env_arg[64];

        if (!cty)
            return false;
        if (ename && rv->n > 0) {
            Sb sb;

            sb_init(&sb);
            sb_printf(&sb, "sc_clenv_%u = ((%s){ ", ci, ename);
            for (i = 0; i < rv->n; i++) {
                const char *op = emit_operand_text(e, &rv->ops[i]);

                if (i)
                    sb_puts(&sb, ", ");
                sb_printf(&sb, ".f%u = %s", i, op ? op : "0");
            }
            sb_puts(&sb, " });");
            em_printf(e, "%s", sb_str(&sb));
            sb_free(&sb);
            snprintf(env_arg, sizeof env_arg, "&sc_clenv_%u", ci);
        } else {
            snprintf(env_arg, sizeof env_arg, "(void *)0");
        }
        em_printf(e, "%s = ((%s){ .fn = %s, .env = %s });",
                  dname, cty, cname, env_arg);
        return true;
    }
    if (ty && (ty->kind == TY_OWN || ty->kind == TY_GC) &&
        ty->elem && ty->elem->kind == TY_FN) {
        const char *cty = em_type_name(e, ty);
        const char *ename = emit_closure_ensure_env(e, cb, pcn, ci);
        char env_arg[64];

        if (!cty)
            return false;
        if (ename && rv->n > 0) {
            char pvar[64];
            Sb sb;

            cw_include(e->cw, "stdlib.h", true);
            snprintf(pvar, sizeof pvar, "sc_clheap_%u", (unsigned)e->ntemp++);
            em_printf(e, "%s *%s = (%s *)malloc(sizeof(%s));",
                      ename, pvar, ename, ename);
            sb_init(&sb);
            sb_printf(&sb, "*%s = ((%s){ ", pvar, ename);
            for (i = 0; i < rv->n; i++) {
                const char *op = emit_operand_text(e, &rv->ops[i]);

                if (i)
                    sb_puts(&sb, ", ");
                sb_printf(&sb, ".f%u = %s", i, op ? op : "0");
            }
            sb_puts(&sb, " });");
            em_printf(e, "%s", sb_str(&sb));
            sb_free(&sb);
            snprintf(env_arg, sizeof env_arg, "%s", pvar);
        } else {
            snprintf(env_arg, sizeof env_arg, "(void *)0");
        }
        if (ty->kind == TY_OWN) {
            if (ename && rv->n > 0) {
                cw_include(e->cw, "stdlib.h", true);
                em_printf(e, "%s = ((%s){ .fn = %s, .drop = free, .env = %s });",
                          dname, cty, cname, env_arg);
            } else {
                em_printf(e, "%s = ((%s){ .fn = %s, .drop = (void (*)(void *))0, .env = %s });",
                          dname, cty, cname, env_arg);
            }
        } else {
            em_printf(e, "%s = ((%s){ .fn = %s, .env = %s });",
                      dname, cty, cname, env_arg);
        }
        return true;
    }
    return false;
}

bool emit_rv_other(Emit *e, const SirPlace *dst, const SirRvalue *rv) {
    const Type *rt;
    uint8_t k;

    if (!e || !dst || !rv)
        return false;
    rt = em_ty(e, lv_rvalue_ty(rv));
    k = lv_rvalue_kind(rv);
    if (k == RV_USE)
        return emit_rv_use(e, dst, rv);
    if (rt && (rt->kind == TY_VEC || rt->kind == TY_MASK))
        return emit_vec_op(e, dst, rv);
    switch (k) {
    case RV_DISCR:
        return emit_rv_discr(e, dst, rv);
    case RV_BOX:
        return emit_rv_box(e, dst, rv);
    default:
        return false;
    }
}
