/* function prototypes, parameters, locals, frame and the
 * per-function analysis.
 *
 * D1: one C function per SIR body; every local is declared at the top and
 * zero-initialised, so -Wmaybe-uninitialized never fires, and a local that is
 * never read gets a `(void)x;` cast so -Wunused-variable, -Wunused-parameter
 * and -Wunused-but-set-variable stay quiet. A function that calls setjmp
 * makes every local volatile (protocol 39, Q172).
 *
 * Q201: restrict_param decides the `restrict`/`const` qualifiers of a
 * parameter, and RSQ_HOIST keeps a slice parameter's struct while a prologue
 * line hoists its pointer (`T *restrict p_N_r = p_N.ptr;`). The place
 * emitter reads the hoisted name for element access.
 *
 * Attribute text comes from emit_fn_attrs. */

#include "lower/emit_int.h"
#include "lower/closure.h"
#include "sir/bounds.h"

#include <string.h>

/* ---- local names ---- */

const char *emit_local_cname(Emit *e, uint32_t idx) {
    const SirLocalDecl *d;

    if (!e)
        return "";
    d = e->body ? lv_body_local(e->body, idx) : NULL;
    if (!d)
        return em_fmt(e, "l_%u", idx);
    if (e->local_name && idx < e->nlocal_name) {
        if (!e->local_name[idx])
            e->local_name[idx] = name_local(e, d, idx);
        return e->local_name[idx] ? e->local_name[idx] : "";
    }
    return name_local(e, d, idx);
}

/* ---- used-local and label analysis ---- */

static void mark_local(Emit *e, uint32_t id) {
    if (e->local_used && id < e->nlocal_used)
        e->local_used[id] = 1;
}

static void mark_label(Emit *e, SirBlock b) {
    if (e->label_used && b != SIR_NONE && b < e->nlabel_used)
        e->label_used[b] = 1;
}

static void scan_place(Emit *e, const SirPlace *p, bool write) {
    uint32_t i, n;
    bool through_deref = false;

    if (!p)
        return;
    n = lv_place_nproj(p);
    for (i = 0; i < n; i++) {
        const SirProj *pr = lv_place_proj(p, i);

        if (!pr)
            break;
        if (lv_proj_kind(pr) == PJ_DEREF)
            through_deref = true;
        if (lv_proj_kind(pr) == PJ_INDEX) {
            SirLocal key = lv_proj_key(pr);

            if (key != SIR_NONE)
                mark_local(e, key);
        }
    }
    if (lv_place_base(p) == PB_LOCAL) {
        if (!write || through_deref)
            mark_local(e, lv_place_id(p));
    }
}

static void scan_operand(Emit *e, const SirOperand *o) {
    if (!o)
        return;
    if (lv_operand_kind(o) == SO_COPY || lv_operand_kind(o) == SO_MOVE)
        scan_place(e, lv_operand_place(o), false);
}

/* A Held literal lowers to an empty record assignment only to carry no
   storage; a local of that type would otherwise trip -Wunused-but-set. */
static bool is_held_adt(Emit *e, const Type *t) {
    const TyCtx *tc;
    const TyHost *h;

    if (!e || !t || t->kind != TY_ADT || !t->decl)
        return false;
    tc = e->tctx ? e->tctx : (e->tc ? e->tc : NULL);
    h = tc ? tyctx_host(tc) : NULL;
    return h && h->flags && (h->flags(h->self, t->decl, NULL) & ADF_HELD) != 0;
}

static void scan_rv(Emit *e, const SirRvalue *rv) {
    uint32_t i, n;

    if (!rv)
        return;
    switch (lv_rvalue_kind(rv)) {
    case RV_REF:
    case RV_LEN:
    case RV_DISCR:
        scan_place(e, lv_rvalue_place(rv), false);
        break;
    default:
        break;
    }
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++)
        scan_operand(e, lv_rvalue_op(rv, i));
}

static bool callee_is_setjmp(Emit *e, const SirTerm *t) {
    const SirCallee *cal = lv_term_call_callee(t);
    const HirDef *d;

    if (!cal)
        return false;
    if (lv_callee_kind(cal) == CL_INTRINSIC &&
        lv_callee_intrinsic(cal) == IN_SETJMP)
        return true;
    d = lv_callee_def(cal);
    if (d) {
        Sym s = lv_def_name(d);
        TyCtx *tc = e->tc ? e->tc : (e->cw ? cw_tyctx(e->cw) : NULL);

        if (tc && s) {
            const char *nm = tyctx_sym_str(tc, s);

            if (nm && strcmp(nm, "setjmp") == 0)
                return true;
        }
    }
    return false;
}

static void scan_term(Emit *e, const SirTerm *t) {
    uint32_t i, n;

    if (!t)
        return;
    switch (lv_term_kind(t)) {
    case TM_GOTO:
        mark_label(e, lv_term_goto_target(t));
        break;
    case TM_SWITCH:
        scan_operand(e, lv_term_switch_discr(t));
        n = lv_term_switch_ncase(t);
        for (i = 0; i < n; i++)
            mark_label(e, lv_case_target(lv_term_switch_case(t, i)));
        mark_label(e, lv_term_switch_otherwise(t));
        break;
    case TM_CALL: {
        const SirCallee *cal = lv_term_call_callee(t);

        if (cal)
            scan_operand(e, lv_callee_fnval(cal));
        n = lv_term_call_nargs(t);
        for (i = 0; i < n; i++)
            scan_operand(e, lv_term_call_arg(t, i));
        scan_place(e, lv_term_call_dest(t), true);
        mark_label(e, lv_term_call_target(t));
        if (callee_is_setjmp(e, t))
            e->fn_volatile = true;
        break;
    }
    case TM_TRAP:
        scan_operand(e, lv_term_trap_msg(t));
        break;
    default:
        break;
    }
}

void emit_fn_analyze(Emit *e, const SirBody *b) {
    uint32_t nb, nlocals, bi, si;
    Arena *a = e->a ? e->a : cw_arena(e->cw);

    if (!e)
        return;
    if (b)
        e->body = b;
    b = e->body;
    nlocals = b ? lv_body_nlocals(b) : 0;
    nb = b ? lv_body_nblocks(b) : 0;
    e->nlocal_used = nlocals;
    e->local_used = nlocals ? arena_alloc(a, nlocals) : NULL;
    if (e->local_used)
        memset(e->local_used, 0, nlocals);
    e->nlabel_used = nb;
    e->label_used = nb ? arena_alloc(a, nb) : NULL;
    if (e->label_used)
        memset(e->label_used, 0, nb);
    e->fn_volatile = false;
    e->bounds = NULL;
    if (!b)
        return;
    if (e->bounds_checks)
        e->bounds = sir_bounds_analyze((SirBody *)(uintptr_t)b, a, true);
    for (bi = 0; bi < nb; bi++) {
        uint32_t ns = lv_block_nstmt(b, bi);

        for (si = 0; si < ns; si++) {
            const SirStmt *st = lv_block_stmt(b, bi, si);
            uint8_t k;

            if (!st)
                continue;
            k = lv_stmt_kind(st);
            switch (k) {
            case ST_ASSIGN:
                scan_place(e, lv_stmt_assign_dst(st), true);
                scan_rv(e, lv_stmt_rvalue(st));
                break;
            case ST_DROP:
            case ST_FREE:
            case ST_CONSUME:
                scan_place(e, lv_stmt_place(st), false);
                break;
            case ST_STORAGE_LIVE:
            case ST_STORAGE_DEAD:
                /* storage markers mention the place but do not read its
                   value: an otherwise unused local still gets `(void)`. */
                break;
            default:
                break;
            }
        }
        scan_term(e, lv_block_term(b, bi));
    }
}

bool emit_fn_local_used(const Emit *e, uint32_t idx) {
    if (!e || !e->local_used || idx >= e->nlocal_used)
        return false;
    return e->local_used[idx] != 0;
}

bool emit_fn_label_used(const Emit *e, SirBlock blk) {
    if (!e || !e->label_used || blk == SIR_NONE || blk >= e->nlabel_used)
        return false;
    return e->label_used[blk] != 0;
}

/* ---- signature spelling ---- */

bool emit_fn_is_main(Emit *e, const HirDef *fn) {
    const char *nm;
    TyCtx *tc = e ? (e->tctx ? e->tctx : e->tc) : NULL;
    Sym s;

    if (!fn || fn->kind != DK_FN || fn->parent)
        return false;
    if (e && e->test_mode)
        return false; /* test mode compiles main but the harness owns main */
    s = fn->name;
    nm = tc && s ? tyctx_sym_str(tc, s) : (s ? intern_str_any(s) : NULL);
    return nm && strcmp(nm, "main") == 0;
}

static const char *fn_cname(Emit *e, const HirDef *fn, const SirBody *b,
                            const char *cname) {
    if (cname && cname[0])
        return cname;
    if (fn)
        return name_def(e, fn);
    if (b && lv_body_name(b)) {
        /* A body without a definition (a hand-built test body): its name is
           the interned spelling. */
        TyCtx *tc = e->tc ? e->tc : (e->cw ? cw_tyctx(e->cw) : NULL);

        if (tc)
            return tyctx_sym_str(tc, lv_body_name(b));
    }
    return "sc_fn";
}

static const char *ret_spelling(Emit *e, const SirBody *b) {
    const Type *ret = em_ty(e, (const Type *)lv_body_ret_ty(b));
    const char *ct;

    if (!ret || em_is_void(ret))
        return "void";
    ct = em_type_name(e, ret);
    return ct ? ct : "void";
}

/* One parameter declarator, with the Q201 qualifiers of restrict_param. */
static const char *param_decl(Emit *e, const HirDef *fn, uint32_t idx,
                              const Type *pt, bool *hoist) {
    const char *name = emit_local_cname(e, idx);
    RestrictQual q = fn ? restrict_param(e, fn, pt) : RSQ_NONE;
    const char *decl;

    *hoist = false;
    if (pt && q == RSQ_RESTRICT && pt->kind == TY_MUT && pt->elem) {
        decl = em_type_decl(e, pt->elem, em_fmt(e, "*restrict %s", name));
        if (decl)
            return decl;
    }
    if (pt && q == RSQ_CONST_RESTRICT && pt->kind == TY_REF && pt->elem) {
        decl = em_type_decl(e, pt->elem, em_fmt(e, "const *restrict %s", name));
        if (decl)
            return decl;
    }
    if (pt && q == RSQ_HOIST &&
        (pt->kind == TY_STR ||
         ((pt->kind == TY_SLICE || pt->kind == TY_SLICE_MUT) && pt->elem))) {
        *hoist = true;
    }
    decl = em_type_decl(e, pt, name);
    if (decl)
        return decl;
    return em_fmt(e, "void *%s", name);
}

static const char *param_list(Emit *e, const HirDef *fn, const SirBody *b) {
    uint32_t nargs = lv_body_nargs(b), i;
    char *s = NULL;
    Arena *a = e->a ? e->a : cw_arena(e->cw);

    if (nargs == 0)
        return "void";
    e->nhoist = nargs + 1;
    e->param_hoist = arena_alloc(a, nargs + 1);
    e->hoist_name = arena_alloc(a, (size_t)(nargs + 1) * sizeof *e->hoist_name);
    memset(e->param_hoist, 0, nargs + 1);
    memset(e->hoist_name, 0, (size_t)(nargs + 1) * sizeof *e->hoist_name);
    for (i = 1; i <= nargs; i++) {
        const Type *pt = em_ty(e, (const Type *)lv_body_local_ty(b, i));
        bool hoist = false;
        const char *decl = param_decl(e, fn, i, pt, &hoist);

        if (hoist) {
            e->param_hoist[i] = 1;
            e->hoist_name[i] = em_fmt(e, "%s_r", emit_local_cname(e, i));
        }
        s = s ? em_fmt(e, "%s, %s", s, decl) : em_fmt(e, "%s", decl);
    }
    return s ? s : "void";
}

static bool body_calls_fn(const SirBody *b, const HirDef *fn) {
    uint32_t bi;

    if (!b || !fn)
        return false;
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirTerm *t = &b->blocks[bi].term;

        if (t->kind == TM_CALL && t->u.call.callee.def == fn)
            return true;
    }
    return false;
}

static bool body_calls_setjmp(const SirBody *b) {
    uint32_t bi;

    if (!b)
        return false;
    for (bi = 0; bi < b->nblocks; bi++) {
        const SirTerm *t = &b->blocks[bi].term;

        if (t && t->kind == TM_CALL && t->u.call.callee.kind == CL_INTRINSIC &&
            t->u.call.callee.intrinsic == IN_SETJMP)
            return true;
    }
    for (bi = 0; bi < b->nclosures; bi++)
        if (b->closures && b->closures[bi] && body_calls_setjmp(b->closures[bi]))
            return true;
    return false;
}

static const char *fn_signature(Emit *e, const HirDef *fn, const SirBody *b,
                                const char *cname, bool is_static) {
    const char *name = emit_fn_is_main(e, fn) ? "main" : fn_cname(e, fn, b, cname);
    const char *attrs = fn ? emit_fn_attrs(e, fn) : "";
    const char *attr_txt = "";
    bool entry = emit_fn_is_main(e, fn);
    const char *ret = entry ? "int" : ret_spelling(e, b);
    const char *params = entry
                       ? "int sc_argc, char **sc_argv"
                       : param_list(e, fn, b);
    size_t alen;

    if (fn && (fn->attrs.flags & PA_WEAK))
        is_static = false;
    if (attrs && attrs[0]) {
        alen = strlen(attrs);
        attr_txt = (attrs[alen - 1] == ' ') ? attrs : em_fmt(e, "%s ", attrs);
    }
    {
        const char *ext = (!is_static && attr_txt[0] && strncmp(attr_txt, "inline", 6) == 0)
                              ? "extern " : "";

        return em_fmt(e, "%s%s%s%s %s(%s)",
                      ext,
                      is_static
                          ? ((entry || (attrs && attrs[0]))
                                 ? "static "
                                 : (body_calls_setjmp(b)
                                        ? "static "
                                        : ((b && !body_calls_fn(b, fn))
                                               ? "static SC_ALWAYS_INLINE "
                                               : "static inline ")))
                          : "",
                      attr_txt, ret, name, params);
    }
}

void emit_fn_proto(Emit *e, const HirDef *fn, const SirBody *b,
                   const char *cname, bool is_static) {
    const char *sig;

    if (!e || !e->cw)
        return;
    if (b)
        e->body = b;
    e->fn = fn;
    sig = fn_signature(e, fn, b ? b : e->body, cname, is_static);
    cw_printf(e->cw, CW_PROTOS, "%s;\n", sig);
}

static bool slice_like_hoist(Emit *e, uint32_t idx, const Type *pt) {
    const char *hname = e->hoist_name[idx];
    const char *elem_ct = pt && pt->elem ? em_type_name(e, pt->elem) : NULL;
    const char *name = emit_local_cname(e, idx);

    if (!hname || !pt)
        return false;
    if (pt->kind == TY_STR) {
        em_printf(e, "const uint8_t *restrict %s = (const uint8_t *)(%s).ptr;",
                  hname, name);
        return true;
    }
    if (!elem_ct)
        return false;
    if (pt->kind == TY_SLICE)
        em_printf(e, "const %s *restrict %s = (const %s *)(%s).ptr;",
                  elem_ct, hname, elem_ct, name);
    else
        em_printf(e, "%s *restrict %s = (%s).ptr;", elem_ct, hname, name);
    return true;
}

static bool is_jmpbuf_ty(Emit *e, const Type *t) {
    const TyCtx *tc;
    const TyHost *h;
    Sym nm;
    const char *s;

    if (!e || !t)
        return false;
    t = ty_prune(t);
    while (t && (t->kind == TY_PTR || t->kind == TY_REF || t->kind == TY_MUT))
        t = ty_prune(t->elem);
    if (!t || t->kind != TY_ADT || !t->decl)
        return false;
    tc = e->tctx ? e->tctx : (e->tc ? e->tc : (e->cw ? cw_tyctx(e->cw) : NULL));
    if (!tc)
        return false;
    h = tyctx_host(tc);
    if (!h || !h->name)
        return false;
    nm = h->name(h->self, t->decl);
    s = nm ? tyctx_sym_str(tc, nm) : NULL;
    return s && strcmp(s, "JmpBuf") == 0;
}

void emit_fn_begin(Emit *e, const SirBody *b, const HirDef *fn,
                   const char *cname, bool is_static) {
    const char *sig;
    uint32_t nlocals, nargs, i;

    if (!e || !e->cw || !b)
        return;
    e->body = b;
    e->fn = fn;
    emit_fn_analyze(e, b);
    nlocals = lv_body_nlocals(b);
    nargs = lv_body_nargs(b);
    e->nlocal_name = nlocals;
    e->local_name = nlocals ? arena_alloc(e->a ? e->a : cw_arena(e->cw),
                                          (size_t)nlocals * sizeof *e->local_name)
                            : NULL;
    if (e->local_name)
        memset(e->local_name, 0, (size_t)nlocals * sizeof *e->local_name);
    sig = fn_signature(e, fn, b, cname, is_static);
    (void)emit_struct_prepare(e, b);
    cw_printf(e->cw, CW_FUNCS, "%s\n{\n", sig);
    e->indent = 1;
    e->ntmp = 0;
    if (emit_fn_is_main(e, fn)) {
        if (cw_once(e->cw, "sc_program_init:proto"))
            cw_printf(e->cw, CW_PROTOS,
                      "void sc_program_init(int argc, char **argv);\n");
        em_printf(e, "sc_program_init(sc_argc, sc_argv);");
        if (nargs == 2) {
            const Type *p1t = em_ty(e, (const Type *)lv_body_local_ty(b, 1));
            const Type *p2t = em_ty(e, (const Type *)lv_body_local_ty(b, 2));
            const char *p1n = emit_local_cname(e, 1);
            const char *p2n = emit_local_cname(e, 2);
            const char *p1d = em_type_decl(e, p1t, p1n);
            const char *p2d = em_type_decl(e, p2t, p2n);
            const char *p2ty = em_type_name(e, p2t);
            if (p1d)
                em_printf(e, "%s = (int32_t)sc_argc;", p1d);
            if (p2d && p2ty)
                em_printf(e, "%s = (%s){ (uint8_t **)sc_argv, (size_t)(sc_argc > 0 ? sc_argc : 0) };",
                          p2d, p2ty);
        }
    }
    for (i = 0; i < nlocals; i++) {
        const Type *t = em_ty(e, (const Type *)lv_body_local_ty(b, i));
        const char *name, *decl;
        const char *vol;

        if (i >= 1 && i <= nargs)
            continue;                     /* parameters are declared above */
        if (!t || em_is_void(t))
            continue;
        if (emit_struct_local_skipped(e, i))
            continue;
        name = emit_local_cname(e, i);
        decl = em_type_decl(e, t, name);
        if (!decl)
            continue;
        vol = (e->fn_volatile && !is_jmpbuf_ty(e, t)) ? "volatile " : "";
        if (emit_struct_local_nozero(e, i) && !e->fn_volatile)
            em_printf(e, "%s%s;", vol, decl);
        else
            em_printf(e, "%s%s = {0};", vol, decl);
    }
    /* Declare C99 storage for concurrency scopes and tasks at function scope
       so pointers remain valid across CFG blocks and never follow a label. */
    for (i = 0; i < lv_body_nblocks(b); i++) {
        const SirTerm *tm = lv_block_term(b, i);
        const SirCallee *cal;
        const SirPlace *dest;
        uint16_t iid;

        if (!tm || lv_term_kind(tm) != TM_CALL)
            continue;
        cal = lv_term_call_callee(tm);
        if (!cal || lv_callee_kind(cal) != CL_INTRINSIC)
            continue;
        dest = lv_term_call_dest(tm);
        if (!emitx_place_present(dest) || dest->base != PB_LOCAL)
            continue;
        iid = lv_call_intrinsic(tm);
        if (iid == IN_SCOPE_ENTER) {
            em_printf(e, "sc_scope_t sc_scope_%u = SC_SCOPE_INIT;", dest->id);
            em_printf(e, "(void)sc_scope_%u;", dest->id);
        } else if (iid == IN_TASK_START) {
            em_printf(e, "sc_task_t sc_task_%u = {{0}};", dest->id);
            em_printf(e, "(void)sc_task_%u;", dest->id);
        }
    }
    if (b->nclosures && b->closures) {
        uint32_t ci;

        for (ci = 0; ci < b->nclosures; ci++) {
            const SirBody *cb = b->closures[ci];
            const char *ename = cb ? emit_closure_ensure_env(e, cb, cname, ci) : NULL;

            if (ename) {
                em_printf(e, "%s sc_clenv_%u = {0};", ename, ci);
                em_printf(e, "(void)sc_clenv_%u;", ci);
            }
        }
    }
    for (i = 1; i <= nargs; i++) {
        const Type *pt = em_ty(e, (const Type *)lv_body_local_ty(b, i));

        if (e->param_hoist && i < e->nhoist && e->param_hoist[i]) {
            if (slice_like_hoist(e, i, pt) && e->hoist_name[i])
                em_printf(e, "(void)%s;", e->hoist_name[i]);
        }
    }
    /* Unused locals and parameters: `(void)x;` quietens -Wunused-variable,
       -Wunused-parameter and -Wunused-but-set-variable. */
    for (i = 0; i < nlocals; i++) {
        const Type *t = em_ty(e, (const Type *)lv_body_local_ty(b, i));

        if (!t || em_is_void(t))
            continue;
        if (emit_struct_local_skipped(e, i))
            continue;
        if (emit_fn_local_used(e, i) && !is_held_adt(e, t))
            continue;
        em_printf(e, "(void)%s;", emit_local_cname(e, i));
    }
}

void emit_fn_end(Emit *e) {
    if (!e)
        return;
    if (e->cw)
        cw_printf(e->cw, CW_FUNCS, "}\n\n");
    emit_struct_clear(e);
    e->indent = 0;
    e->body = NULL;
    e->fn = NULL;
    e->nlocal_used = 0;
    e->local_used = NULL;
    e->nlabel_used = 0;
    e->label_used = NULL;
    e->nhoist = 0;
    e->param_hoist = NULL;
    e->hoist_name = NULL;
    e->local_name = NULL;
    e->nlocal_name = 0;
    e->fn_volatile = false;
    e->org = NULL;
}
