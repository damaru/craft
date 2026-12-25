/* unit emission assembly.
 *
 * One unit is lowered into memory: the writers of lower/cwriter.h collect the
 * sections, this file walks the unit's top-level SIR bodies from the roots
 * (public non-generic items, main, extern "C" exports and, in test mode,
 * test items), pulls in the private bodies reachable from them, and drains
 * the monomorphiser worklist. A relaxed unit (Q203) emits its own
 * non-generic definitions into the main writer and every generic instance
 * into the strict writer, so the second file is compiled with strict flags
 * while the main file's FP_CONTRACT pragma follows the unit mode.
 *
 * The CExport list records the external C names defined by the unit. */

#include "lower/emit_int.h"
#include "lower/closure.h"
#include "sir/bounds.h"
#include "lower/mono.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/intern.h"
#include "base/srcmap.h"
#include "driver/sumry.h"
#include "lower/consts.h"
#include "lower/ctype.h"
#include "lower/layout.h"
#include "lower/names.h"
#include "sema/generics.h"
#include "sema/reqs.h"
#include "sema/tc.h"

typedef struct UnitBody {
    const SirBody *body;
    const HirDef *def;
    bool root;
    bool reach;
    bool need_external;   /* reached from a generic body: instances live in other units */
    bool imported_inline; /* pragma(inline) body imported into this unit */
} UnitBody;

typedef struct UnitExport {
    CExport rec;
    bool set;
} UnitExport;

static const char *sym_text(const Emit *e, Sym s) {
    const TyCtx *tc = e ? (e->tctx ? e->tctx : (e->tc ? e->tc : NULL)) : NULL;

    if (!s)
        return "";
    if (tc) {
        const char *p = tyctx_sym_str(tc, s);

        if (p && p[0])
            return p;
    }
    {
        const char *p = intern_str_any(s);

        return p ? p : "";
    }
}

static bool has_body(const HirDef *d) {
    if (!d || (d->flags & DF_FOREIGN))
        return false;
    if (d->kind != DK_FN && d->kind != DK_METHOD && d->kind != DK_TEST)
        return false;
    return d->as.fn.body != NULL;
}

static bool pos_eq(Pos a, Pos b) {
    return a.file == b.file && a.off == b.off;
}

static bool def_matches_body(const HirDef *d, const SirBody *b) {
    HirId id;

    if (!d || !b || !has_body(d))
        return false;
    id = d->ast ? d->ast->id : SIR_NONE;
    if (id != SIR_NONE && id == lv_body_decl(b))
        return true;
    return lv_def_name(d) == lv_body_name(b) &&
           pos_eq(lv_def_pos(d), lv_body_pos(b));
}

static const HirDef *find_body_def(const HirUnit *hu, const SirBody *b) {
    uint32_t i, k, n = 0;
    const HirDef *const *items;

    if (!hu || !b)
        return NULL;
    items = lv_unit_items(hu, &n);
    for (i = 0; i < n; i++) {
        const HirDef *d = items ? items[i] : NULL;

        if (!d)
            continue;
        if (def_matches_body(d, b))
            return d;
        if (d->kind == DK_SATISFY) {
            for (k = 0; k < d->as.sat.ops.n; k++) {
                const HirDef *op = d->as.sat.ops.v ? d->as.sat.ops.v[k] : NULL;

                if (op && (op->kind == DK_FN || op->kind == DK_METHOD) &&
                    def_matches_body(op, b))
                    return op;
            }
        }
    }
    return NULL;
}

static bool is_main_def(const Emit *e, const HirDef *d) {
    const char *nm;

    if (!d || lv_def_kind(d) != DK_FN)
        return false;
    nm = sym_text(e, lv_def_name(d));
    return nm && strcmp(nm, "main") == 0;
}

static bool def_external(const Emit *e, const HirDef *d) {
    if (!d)
        return false;
    if (lv_fn_needs_mono(d))
        return false;
    if (lv_def_flags(d) & (DF_PUB | DF_EXPORT_C | DF_HIDDEN))
        return true;
    if (e && e->test_mode && lv_def_is_test(d))
        return true;
    return is_main_def(e, d);
}

static bool body_generic(const HirDef *d, const SirBody *b) {
    if (d)
        return lv_fn_needs_mono(d);
    if (b && (lv_body_flags(b) & BODY_GENERIC))
        return true;
    return false;
}

static const char *display_path_of(Emit *e, const HirUnit *hu) {
    Sema *s;

    if (e && e->o && e->o->display_path && e->o->display_path[0])
        return e->o->display_path;
    s = emitx_sema(e);
    if (s && s->map && hu)
        return srcmap_path(s->map, hu->file);
    return "";
}

static const char *canon_path_of(const HirUnit *hu, const char *display) {
    const Module *m = hu ? hu->mod : NULL;

    if (m) {
        if (m->rel && m->rel[0])
            return m->rel;
        if (m->path && m->path[0])
            return m->path;
    }
    return display ? display : "";
}

static void prepare_context(Emit *e) {
    Sema *s;
    Tc *stc = NULL;
    Arena *a;

    if (!e)
        return;
    if (!e->o && e->opts)
        e->o = e->opts;
    if (!e->opts && e->o)
        e->opts = e->o;
    if (!e->a && e->arena)
        e->a = e->arena;
    if (!e->arena && e->a)
        e->arena = e->a;
    a = e->a ? e->a : (e->cw ? cw_arena(e->cw) : NULL);
    e->a = a;
    e->arena = a;
    if (!e->u && e->unit)
        e->u = e->unit;
    if (!e->unit && e->u)
        e->unit = e->u;
    if (!e->hu && e->u)
        e->hu = lv_s_unit_hir(e->u);
    if (!e->d && e->o && e->o->chk)
        e->d = e->o->chk->diags;
    s = emitx_sema(e);
    if (!e->sema && s)
        e->sema = s;
    if (s)
        stc = tc_for_sema(s);
    if (!e->sema_tc)
        e->sema_tc = stc;
    if (!e->tctx && stc)
        e->tctx = stc->tctx;
    if (!e->tc)
        e->tc = e->tctx ? e->tctx : (e->sema_tc ? e->sema_tc->tctx : NULL);
    if (!e->gen && e->o)
        e->gen = e->o->gen;
    if (!e->gen && s)
        e->gen = gen_ctx(s);
    if (!e->mg && a)
        e->mg = mg_new(a);
    if (!e->hdr && a)
        e->hdr = nameset_new(a);
    if (!e->sum && a)
        e->sum = summary_new(a);
    if (e->o) {
        e->line_directives = e->o->line_directives;
        e->test_mode = e->o->test_mode;
        e->bounds_checks = e->o->bounds_checks;
        e->restrict_off = e->o->restrict_off;
        if (!e->display_path)
            e->display_path = display_path_of(e, e->hu);
    }
}

static Cw *make_writer(Emit *e, bool relaxed) {
    Cw *w;
    Sema *s = emitx_sema(e);
    const char *display = display_path_of(e, e->hu);
    const char *canon = canon_path_of(e->hu, display);

    w = cw_new(e->a, s ? s->map : NULL, display,
               e->o ? e->o->line_directives : false);
    ctype_bind(w, e->tctx, canon);
    cw_set_model(w, e->model);
    cw_set_hir_units(w, true);
    cw_set_line_directives(w, e->o ? e->o->line_directives : false);
    cw_set_fp_contract(w, relaxed);
    return w;
}

static void mark_def_reach(const HirDef *def, UnitBody *ents, uint32_t n,
                           bool *changed, bool from_generic) {
    uint32_t i;

    if (!def)
        return;
    for (i = 0; i < n; i++) {
        if (ents[i].def != def)
            continue;
        if (body_generic(ents[i].def, ents[i].body))
            continue;
        if (ents[i].reach && (!from_generic || ents[i].need_external))
            continue;
        if (from_generic && !ents[i].need_external) {
            ents[i].need_external = true;
            *changed = true;
        }
        if (!ents[i].reach) {
            ents[i].reach = true;
            *changed = true;
        }
        break;
    }
}

static void scan_body_edges(Emit *e, const SirBody *b, UnitBody *ents, uint32_t n,
                            uint32_t from, bool *changed) {
    uint32_t blk, nb = lv_body_nblocks(b), ns, si;
    ReqId drop_rid = (e && e->gen) ? req_known(e->gen, PR_DROP) : 0;
    bool from_generic = from < n && ents[from].need_external;

    for (blk = 0; blk < nb; blk++) {
        const SirTerm *t = lv_block_term(b, blk);
        const SirCallee *cal;
        const HirDef *def;

        if (t && lv_term_kind(t) == TM_CALL) {
            cal = lv_term_call_callee(t);
            if (cal && lv_callee_kind(cal) == CL_FN) {
                def = lv_callee_def(cal);
                mark_def_reach(def, ents, n, changed, from_generic);
            }
        }
        ns = lv_block_nstmt(b, blk);
        for (si = 0; si < ns; si++) {
            const SirStmt *st = lv_block_stmt(b, blk, si);
            const SirPlace *p;
            const Type *ty;

            /* A function designator taken as a value is an opaque constant;
               its defining body is still referenced (function pointer stored
               in a struct field, argument or local) and must be emitted. */
            if (st && lv_stmt_kind(st) == ST_ASSIGN) {
                const SirRvalue *rv = lv_stmt_rvalue(st);
                const SirOperand *op = rv && lv_rvalue_kind(rv) == RV_USE
                                           ? lv_rvalue_op(rv, 0) : NULL;
                const HirExpr *hx = e && e->hu ? lv_origin_expr(lv_stmt_origin(st))
                                               : NULL;

                if (op && lv_operand_kind(op) == SO_CONST &&
                    lv_operand_const(op) == NULL && hx &&
                    (hx->kind == HX_DEF || hx->kind == HX_QUAL) && hx->def) {
                    mark_def_reach(hx->def, ents, n, changed, from_generic);
                }
            }
            if (!drop_rid || !st || lv_stmt_kind(st) != ST_DROP)
                continue;
            p = lv_stmt_drop_place(st);
            if (!p || p->id == SIR_NONE || p->id >= b->nlocals)
                continue;
            ty = b->locals[p->id].ty ? ty_prune(b->locals[p->id].ty) : NULL;
            if (!ty || ty->kind != TY_ADT)
                continue;
            {
                const Env *env = gen_env(e->gen);
                Resolution res = req_resolve(e->gen, env, drop_rid, &ty, 1, RM_STRICT);

                if (res.kind == RES_FOUND && res.sat && res.sat->nbinds > 0)
                    mark_def_reach((const HirDef *)res.sat->binds[0].fn,
                                   ents, n, changed, from_generic);
            }
        }
    }
    {
        uint32_t ci, nc = lv_body_nclosures(b);

        for (ci = 0; ci < nc; ci++) {
            const SirBody *cb = lv_body_closure(b, ci);

            if (cb)
                scan_body_edges(e, cb, ents, n, from, changed);
        }
    }
}

static void scan_init_fns(const HirExpr *ex, UnitBody *ents, uint32_t n,
                          bool *changed) {
    uint32_t i, nl = 0;
    const HirExpr *const *list;

    if (!ex)
        return;
    if (lv_expr_kind(ex) == HK_COERCE) {
        scan_init_fns(lv_expr_co_operand(ex), ents, n, changed);
        return;
    }
    if ((lv_expr_kind(ex) == HX_DEF || lv_expr_kind(ex) == HX_QUAL) &&
        lv_expr_def(ex)) {
        mark_def_reach(lv_expr_def(ex), ents, n, changed, false);
        return;
    }
    scan_init_fns(lv_expr_a(ex), ents, n, changed);
    scan_init_fns(lv_expr_b(ex), ents, n, changed);
    list = lv_expr_list(ex, &nl);
    for (i = 0; i < nl; i++)
        scan_init_fns(list[i], ents, n, changed);
}

static void reachability(Emit *e, UnitBody *ents, uint32_t n) {
    uint32_t i;
    bool changed = true;

    for (i = 0; i < n; i++) {
        UnitBody *u = &ents[i];

        if (!u->body || !u->def)
            continue;
        if (body_generic(u->def, u->body)) {
            /* Generic bodies are instantiated in the calling unit, but the
               private helpers they call still belong to this unit and must
               be emitted (with external linkage) here. */
            if (lv_def_flags(u->def) & (DF_PUB | DF_EXPORT_C | DF_HIDDEN)) {
                u->reach = true;
                u->need_external = true;
            }
            continue;
        }
        if (u->imported_inline)
            u->root = false;
        else if (lv_def_is_test(u->def))
            u->root = e->test_mode;
        else if (is_main_def(e, u->def))
            u->root = true;
        else if (lv_def_flags(u->def) & (DF_PUB | DF_EXPORT_C | DF_HIDDEN))
            u->root = true;
        u->reach = u->root;
    }
    if (e && e->gen) {
        for (SatId sid = 1; ; sid++) {
            const Sat *sat = sat_get(e->gen, sid);

            if (!sat)
                break;
            for (uint32_t bi = 0; bi < sat->nbinds; bi++)
                /* An implementation may be used from another unit (the drop glue
                   for a returned ADT is generated in its caller), so its bound
                   function must have external linkage as well. */
                mark_def_reach((const HirDef *)sat->binds[bi].fn, ents, n, &changed, true);
        }
    }
    if (e && e->hu) {
        uint32_t ni = 0;
        const HirDef *const *items = lv_unit_items(e->hu, &ni);

        for (i = 0; i < ni; i++) {
            const HirDef *d = items[i];

            if (d && (d->kind == DK_CONST || d->kind == DK_VAR) &&
                d->as.cnst.init)
                scan_init_fns(d->as.cnst.init, ents, n, &changed);
        }
    }
    while (changed) {
        changed = false;
        for (i = 0; i < n; i++) {
            if (!ents[i].reach || !ents[i].body)
                continue;
            scan_body_edges(e, ents[i].body, ents, n, i, &changed);
        }
    }
}

typedef struct LadderCand {
    uint32_t blk;
    uint32_t split;
    uint32_t ns;
    uint32_t len;
    uint32_t redirect_lbl; /* 0 = owner (not redirected), >0 = target label id */
} LadderCand;

typedef struct LadderLbl {
    uint32_t blk;
    uint32_t stmt_idx;
    uint32_t id;
} LadderLbl;

static bool ladder_place_eq(const SirPlace *a, const SirPlace *b) {
    uint32_t i;

    if (!a || !b)
        return a == b;
    if (a->base != b->base || a->id != b->id || a->nproj != b->nproj)
        return false;
    for (i = 0; i < a->nproj; i++) {
        if (a->proj[i].kind != b->proj[i].kind ||
            a->proj[i].idx != b->proj[i].idx ||
            a->proj[i].key != b->proj[i].key)
            return false;
    }
    return true;
}

static bool ladder_op_eq(const SirOperand *a, const SirOperand *b) {
    if (!a || !b)
        return a == b;
    if (a->kind != b->kind || a->flags != b->flags)
        return false;
    if (a->kind == (uint8_t)SO_CONST)
        return memcmp(&a->k, &b->k, sizeof a->k) == 0;
    return ladder_place_eq(&a->place, &b->place);
}

static bool ladder_stmt_eq(const SirStmt *a, const SirStmt *b) {
    uint32_t i;

    if (!a || !b)
        return false;
    if (a->kind != b->kind)
        return false;
    if (a->org.hir != b->org.hir ||
        a->org.pos.file != b->org.pos.file ||
        a->org.pos.off != b->org.pos.off)
        return false;
    switch (a->kind) {
    case ST_DROP:
        return ladder_place_eq(&a->u.drop.place, &b->u.drop.place);
    case ST_FREE:
    case ST_CONSUME:
        return ladder_place_eq(&a->u.place, &b->u.place);
    case ST_STORAGE_LIVE:
    case ST_STORAGE_DEAD:
        return a->u.local == b->u.local;
    case ST_ASSIGN:
        if (!ladder_place_eq(&a->u.assign.dst, &b->u.assign.dst))
            return false;
        if (a->u.assign.rv.kind != b->u.assign.rv.kind ||
            a->u.assign.rv.sub != b->u.assign.rv.sub ||
            a->u.assign.rv.n != b->u.assign.rv.n)
            return false;
        if ((a->u.assign.rv.kind == (uint8_t)RV_REF ||
             a->u.assign.rv.kind == (uint8_t)RV_LEN ||
             a->u.assign.rv.kind == (uint8_t)RV_DISCR) &&
            !ladder_place_eq(&a->u.assign.rv.place, &b->u.assign.rv.place))
            return false;
        for (i = 0; i < a->u.assign.rv.n; i++) {
            if (!ladder_op_eq(&a->u.assign.rv.ops[i], &b->u.assign.rv.ops[i]))
                return false;
        }
        return true;
    default:
        return false;
    }
}

static bool emit_blocks(Emit *e) {
    const SirBody *b = e->body;
    uint32_t nb, blk, i, j, nc = 0, nl = 0, next_lbl = 1;

    if (e->stree)
        return emit_struct_emit(e);
    LadderCand *cands = NULL;
    LadderLbl *lbls = NULL;
    uint32_t *cand_for_blk = NULL;
    const struct SirBoundsPlan *saved_bounds = e->bounds;
    Arena *a, *bounds_arena = NULL;

    if (!b)
        return false;
    nb = lv_body_nblocks(b);
    a = e->a ? e->a : cw_arena(e->cw);
    if (e->bounds_checks) {
        bounds_arena = arena_new();
        e->bounds = sir_bounds_analyze((SirBody *)(uintptr_t)b, bounds_arena, true);
    } else {
        e->bounds = NULL;
    }
    if (nb > 0 && a) {
        cands = xcalloc(nb, sizeof *cands);
        lbls = xcalloc(nb, sizeof *lbls);
        cand_for_blk = xcalloc(nb, sizeof *cand_for_blk);
        for (blk = 0; blk < nb; blk++)
            cand_for_blk[blk] = SIR_NONE;

        /* 1. Identify blocks ending in TM_RETURN with a defer-copy suffix. */
        for (blk = 0; blk < nb; blk++) {
            const SirTerm *t = lv_block_term(b, blk);
            uint32_t ns, split;

            if (!t || lv_term_kind(t) != TM_RETURN)
                continue;
            ns = lv_block_nstmt(b, blk);
            if (ns == 0)
                continue;
            split = ns;
            while (split > 0) {
                const SirStmt *st = lv_block_stmt(b, blk, split - 1);

                if (!st || lv_origin_defer(lv_stmt_origin(st)) == SIR_NONE)
                    break;
                split--;
            }
            if (split < ns) {
                cand_for_blk[blk] = nc;
                cands[nc].blk = blk;
                cands[nc].split = split;
                cands[nc].ns = ns;
                cands[nc].len = ns - split;
                cands[nc].redirect_lbl = 0;
                nc++;
            }
        }

        /* 2. Sort candidate indices by descending suffix length so longer
              ladders become canonical owners for shorter matching suffixes. */
        for (i = 0; i < nc; i++) {
            for (j = i + 1; j < nc; j++) {
                if (cands[j].len > cands[i].len) {
                    LadderCand tmp = cands[i];
                    cands[i] = cands[j];
                    cands[j] = tmp;
                }
            }
        }
        for (i = 0; i < nc; i++)
            cand_for_blk[cands[i].blk] = i;

        /* 3. Match each candidate suffix against an existing owner suffix. */
        for (i = 0; i < nc; i++) {
            LadderCand *c = &cands[i];

            for (j = 0; j < i; j++) {
                LadderCand *own = &cands[j];
                uint32_t off, k;
                bool match = true;

                if (own->redirect_lbl != 0 || own->len < c->len)
                    continue;
                off = own->ns - c->len;
                for (k = 0; k < c->len; k++) {
                    if (!ladder_stmt_eq(lv_block_stmt(b, c->blk, c->split + k),
                                        lv_block_stmt(b, own->blk, off + k))) {
                        match = false;
                        break;
                    }
                }
                if (match) {
                    uint32_t id = 0, m;

                    for (m = 0; m < nl; m++) {
                        if (lbls[m].blk == own->blk &&
                            lbls[m].stmt_idx == off) {
                            id = lbls[m].id;
                            break;
                        }
                    }
                    if (id == 0) {
                        id = next_lbl++;
                        lbls[nl].blk = own->blk;
                        lbls[nl].stmt_idx = off;
                        lbls[nl].id = id;
                        nl++;
                    }
                    c->redirect_lbl = id;
                    break;
                }
            }
        }
    }

    for (blk = 0; blk < nb; blk++) {
        uint32_t ns, si, m;
        uint32_t ci = cand_for_blk ? cand_for_blk[blk] : SIR_NONE;
        uint32_t stop_at = SIR_NONE;
        uint32_t redir_id = 0;

        if (emit_fn_label_used(e, blk)) {
            const char *lbl = emitx_block(e, blk);

            cw_printf(e->cw, CW_FUNCS, "%s: ;\n", lbl ? lbl : "sc_bb0");
        }
        if (ci != SIR_NONE && cands[ci].redirect_lbl != 0) {
            stop_at = cands[ci].split;
            redir_id = cands[ci].redirect_lbl;
        }
        ns = lv_block_nstmt(b, blk);
        for (si = 0; si < ns; si++) {
            const SirStmt *st;

            if (si == stop_at) {
                em_printf(e, "goto sc_defer_lbl_%u;", redir_id);
                break;
            }
            for (m = 0; m < nl; m++) {
                if (lbls[m].blk == blk && lbls[m].stmt_idx == si)
                    cw_printf(e->cw, CW_FUNCS, "sc_defer_lbl_%u: ;\n",
                              lbls[m].id);
            }
            st = lv_block_stmt(b, blk, si);
            if (!st)
                continue;
            e->org = lv_stmt_origin(st);
            if (!emit_sir_stmt(e, st)) {
                free(cands);
                free(lbls);
                free(cand_for_blk);
                arena_free(bounds_arena);
                e->bounds = saved_bounds;
                return false;
            }
        }
        if (redir_id == 0) {
            const SirTerm *t = lv_block_term(b, blk);

            emit_bounds_guards(e, blk);
            if (t) {
                e->org = lv_term_origin(t);
                if (!emit_sir_term(e, t)) {
                    free(cands);
                    free(lbls);
                    free(cand_for_blk);
                    arena_free(bounds_arena);
                    e->bounds = saved_bounds;
                    return false;
                }
            }
        }
    }
    free(cands);
    free(lbls);
    free(cand_for_blk);
    arena_free(bounds_arena);
    e->bounds = saved_bounds;
    return true;
}

static const char *closure_ret_ct(Emit *e, const Type *rt, const char *cname) {
    char key[300];
    const char *tname = em_fmt(e, "sc_clret_%s", cname);
    const char *decl;

    if (!e || !e->cw || !rt || !tname)
        return "void";
    decl = em_type_decl(e, rt, tname);
    if (!decl)
        return "void";
    snprintf(key, sizeof key, "clret:%s", cname);
    if (cw_once(e->cw, key))
        cw_printf(e->cw, CW_TYPES, "typedef %s;\n", decl);
    return tname;
}

static bool emit_closure_body(Emit *e, const SirBody *parent,
                              const char *parent_cname, uint32_t ci,
                              const SirBody *cb) {
    Emit saved = *e;
    const char *cname, *ename = NULL, *ret_ct;
    const Type *rt;
    uint32_t i, nargs, nlocals, k = 0;
    bool need_env;
    Sb sig;
    char proto_key[256];

    if (!cb || !e->cw)
        return false;
    need_env = emit_closure_needs_env_param(parent, ci, cb);
    cname = emit_closure_cname(e, parent_cname, ci);
    if (emit_closure_upvar_count(cb) > 0)
        ename = emit_closure_ensure_env(e, cb, parent_cname, ci);
    if (!cname)
        return false;

    e->fn = NULL;
    e->body = cb;
    e->nhoist = 0;
    e->param_hoist = NULL;
    e->hoist_name = NULL;
    e->bounds = NULL;
    e->bounds_arena = NULL;
    emit_fn_analyze(e, cb);
    nlocals = lv_body_nlocals(cb);
    nargs = lv_body_nargs(cb);
    e->nlocal_name = nlocals;
    e->local_name = nlocals ? arena_alloc(e->a ? e->a : cw_arena(e->cw),
                                          (size_t)nlocals * sizeof *e->local_name)
                            : NULL;
    if (e->local_name)
        memset(e->local_name, 0, (size_t)nlocals * sizeof *e->local_name);
    e->stree = NULL;
    e->local_skip = NULL;
    e->nlocal_skip = 0;
    e->inl_expr = NULL;
    e->ninl_expr = 0;
    (void)emit_struct_prepare(e, cb);

    rt = nlocals ? em_ty(e, lv_body_local_ty(cb, 0)) : NULL;
    ret_ct = (rt && !em_is_void(rt)) ? closure_ret_ct(e, rt, cname) : "void";
    sb_init(&sig);
    sb_printf(&sig, "static inline %s %s(", ret_ct ? ret_ct : "void", cname);
    if (need_env) {
        sb_puts(&sig, "void *sc_env_p");
        for (i = 1; i <= nargs; i++) {
            const Type *pt = em_ty(e, lv_body_local_ty(cb, i));
            const char *pn = emit_local_cname(e, i);
            const char *pd = pt ? em_type_decl(e, pt, pn) : NULL;

            sb_puts(&sig, ", ");
            sb_puts(&sig, pd ? pd : "int");
        }
    } else if (nargs == 0) {
        sb_puts(&sig, "void");
    } else {
        for (i = 1; i <= nargs; i++) {
            const Type *pt = em_ty(e, lv_body_local_ty(cb, i));
            const char *pn = emit_local_cname(e, i);
            const char *pd = pt ? em_type_decl(e, pt, pn) : NULL;

            if (i > 1)
                sb_puts(&sig, ", ");
            sb_puts(&sig, pd ? pd : "int");
        }
    }
    sb_putc(&sig, ')');
    snprintf(proto_key, sizeof proto_key, "clproto:%s", cname);
    if (cw_once(e->cw, proto_key))
        cw_printf(e->cw, CW_PROTOS, "%s;\n", sb_str(&sig));
    cw_printf(e->cw, CW_FUNCS, "%s\n{\n", sb_str(&sig));
    sb_free(&sig);
    e->indent = 1;
    e->ntmp = 0;

    if (need_env) {
        if (ename)
            em_printf(e, "%s *sc_env = (%s *)sc_env_p;", ename, ename);
        else
            em_printf(e, "(void)sc_env_p;");
    }
    for (i = 0; i < nlocals; i++) {
        const Type *t = em_ty(e, lv_body_local_ty(cb, i));
        const char *name, *decl;

        if (i >= 1 && i <= nargs)
            continue;
        if (!t || em_is_void(t))
            continue;
        if (emit_struct_local_skipped(e, i))
            continue;
        name = emit_local_cname(e, i);
        decl = em_type_decl(e, t, name);
        if (!decl)
            continue;
        if ((cb->locals[i].flags & LF_UPVAR) && ename)
            em_printf(e, "%s = sc_env->f%u;", decl, k++);
        else if (emit_struct_local_nozero(e, i))
            em_printf(e, "%s;", decl);
        else
            em_printf(e, "%s = {0};", decl);
    }
    for (i = 0; i < nlocals; i++) {
        const Type *t = em_ty(e, lv_body_local_ty(cb, i));

        if (!t || em_is_void(t))
            continue;
        if (emit_struct_local_skipped(e, i))
            continue;
        if ((cb->locals[i].flags & LF_UPVAR) || emit_fn_local_used(e, i))
            continue;
        em_printf(e, "(void)%s;", emit_local_cname(e, i));
    }
    if (!emit_blocks(e)) {
        emit_fn_end(e);
        *e = saved;
        return false;
    }
    emit_fn_end(e);
    emit_dyn_flush(e);
    *e = saved;
    return !e->failed;
}

static bool emit_body(Emit *e, const HirDef *fn, const SirBody *b,
                      const char *cname, bool is_static) {
    uint32_t ci;

    if (!e || !e->cw || !b)
        return false;
    /* Emit closure bodies (and their prototypes/env types) before the parent
       body so every RV_CLOSURE reference is already declared. */
    for (ci = 0; ci < b->nclosures; ci++) {
        if (b->closures && b->closures[ci]) {
            if (!emit_closure_body(e, b, cname, ci, b->closures[ci]))
                return false;
        }
    }
    e->fn = fn;
    e->body = b;
    sumry_note_start(e, cname);
    emit_fn_begin(e, b, fn, cname, is_static);
    if (!emit_blocks(e)) {
        emit_fn_end(e);
        return false;
    }
    emit_fn_end(e);
    emit_dyn_flush(e);
    return !e->failed;
}

static bool add_export(Emit *e, UnitExport *exps, size_t cap, size_t *n,
                       const char *name, Type *ty, bool pub, const HirDef *def) {
    CExport *r;
    if (!exps || !n || *n >= cap || !name || !*name)
        return false;
    r = &exps[*n].rec;
    r->name = name;
    r->ty = ty;
    r->pub = pub;
    r->src_name = NULL;
    r->file = NULL;
    r->line = 0;
    r->is_test = false;
    if (e && def && lv_def_is_test(def)) {
        Sema *s = emitx_sema(e);
        const char *dp = display_path_of(e, lv_s_unit_hir(e->u));
        r->is_test = true;
        r->src_name = sym_text(e, lv_def_name(def));
        r->file = dp ? dp : "";
        r->line = (s && s->map) ? srcmap_linecol(s->map, lv_def_pos(def)).line : 0;
    }
    exps[*n].set = true;
    (*n)++;
    return true;
}

static bool ct_only_static(Emit *e, const HirDef *d) {
    const Type *t = lv_def_type(d);
    const HirDef *decl;
    const char *nm;
    TyCtx *tc = e->tctx ? e->tctx : (e->tc ? e->tc : NULL);

    if (!t || t->kind != TY_ADT)
        return false;
    decl = lv_ty_adt_decl(t);
    if (decl && (lv_def_flags(decl) & DF_COMPTIME_ONLY) != 0)
        return true;
    nm = (tc && decl) ? lv_def_text(tc, decl) : NULL;
    if (!nm && decl)
        nm = intern_str_any(lv_def_name(decl));
    return nm && (strcmp(nm, "token") == 0 || strcmp(nm, "prop") == 0);
}

static void emit_foreign_data(Emit *e) {
    const HirUnit *hu = lv_s_unit_hir(e->u);
    uint32_t i, n;

    if (!hu || !hu->scope)
        return;
    n = hu->scope->n;
    for (i = 0; i < n; i++) {
        const HirDef *d = hu->scope->v[i];
        DefKind k;
        const Type *vt;
        const char *nm, *decl;

        if (!d || (lv_def_flags(d) & DF_CINCLUDE))
            continue;
        k = lv_def_kind(d);
        if ((k != DK_VAR && k != DK_CONST) || !(lv_def_flags(d) & DF_FOREIGN))
            continue;
        vt = lv_def_type(d);
        nm = name_def(e, d);
        if (!vt || !nm || !nm[0])
            continue;
        decl = ctype_of_decl(e->cw_main, vt, nm);
        if (!decl)
            continue;
        if (k == DK_CONST) {
            const char *q = strncmp(decl, "const ", 6) == 0 ? "" : "const ";

            cw_printf(e->cw_main, CW_FOREIGN, "extern %s%s;\n", q, decl);
        } else {
            cw_printf(e->cw_main, CW_FOREIGN, "extern %s;\n", decl);
        }
    }
}

static bool emit_statics(Emit *e, UnitExport *exps, size_t cap, size_t *nexp) {
    uint32_t i, n = lv_unit_nstatics(e->u);

    emit_foreign_data(e);
    for (i = 0; i < n; i++) {
        const HirDef *d = lv_unit_static(e->u, i);
        const char *nm;

        if (!d || ct_only_static(e, d))
            continue;
        e->cw = e->cw_main;
        nm = const_static_decl(e, d);
        if (!nm) {
            emitx_error(e, E_405, lv_def_pos(d),
                        "cannot lower static '%s'", sym_text(e, lv_def_name(d)));
            return false;
        }
        if (lv_def_flags(d) & (DF_PUB | DF_EXPORT_C)) {
            const char *cname = name_def(e, d);

            (void)add_export(e, exps, cap, nexp, cname,
                             (Type *)lv_def_type(d),
                             (lv_def_flags(d) & DF_PUB) != 0, d);
        }
    }
    return true;
}

static bool emit_roots_phase(Emit *e, UnitBody *ents, uint32_t n,
                             UnitExport *exps, size_t cap, size_t *nexp) {
    uint32_t i;

    for (i = 0; i < n; i++) {
        UnitBody *u = &ents[i];
        const char *cname;
        bool is_static;

        if (!u->reach || !u->body || !u->def)
            continue;
        if (body_generic(u->def, u->body))
            continue;
        e->cw = e->cw_main;
        e->inst = NULL;
        e->fn = u->def;
        e->body = u->body;
        if (e->mono)
            mono_set_current(e->mono, NULL);
        cname = name_def(e, u->def);
        is_static = u->imported_inline || (!def_external(e, u->def) && !u->need_external);
        emit_fn_proto(e, u->def, u->body, cname, is_static);
        if (!emit_body(e, u->def, u->body, cname, is_static))
            return false;
        if (!is_static)
            (void)add_export(e, exps, cap, nexp, cname,
                             (Type *)lv_def_type(u->def),
                             (lv_def_flags(u->def) & DF_PUB) != 0, u->def);
    }
    return true;
}

static bool emit_instances_phase(Emit *e) {
    Mono *m = e->mono;
    const Inst *in;

    if (!m)
        return true;
    while ((in = mono_next(m)) != NULL) {
        const HirDef *def = in && in->def ? (const HirDef *)in->def : NULL;
        const SirBody *body;
        Cw *target;
        const char *cname;
        uint32_t i;

        if (!def) {
            emitx_error(e, E_405, (Pos){ 0, 0 },
                        "instantiation has no definition");
            return false;
        }
        body = mono_body(m, in);
        if (!body) {
            emitx_error(e, E_405, lv_def_pos(def),
                        "cannot build the body of instantiation '%s'",
                        sym_text(e, lv_def_name(def)));
            return false;
        }
        mono_set_current(m, in);
        target = e->strict_cw ? e->strict_cw : e->cw_main;
        e->cw = target;
        e->inst = in;
        e->fn = def;
        e->body = body;
        cname = name_inst(e, in);
        if (!cname || !*cname)
            cname = name_def(e, def);
        /* A strict file is a separate translation unit of the same unit:
           its instances stay internal to the unit's two files but the
           non-generic file needs an extern prototype to call one. */
        if (target == e->strict_cw) {
            emit_fn_proto(e, def, body, cname, false);
            e->cw = e->cw_main;
            emit_fn_proto(e, def, body, cname, false);
            e->cw = target;
        } else {
            emit_fn_proto(e, def, body, cname, true);
        }
        /* Children of an instance body are not separate top-level bodies;
           emit_blocks writes the top-level body and the closure emitter owns child bodies. */
        (void)i;
        if (!emit_body(e, def, body, cname, target != e->strict_cw))
            return false;
    }
    e->inst = NULL;
    e->cw = e->cw_main;
    return true;
}

bool emit_unit_run(Emit *e, LowerOut *out) {
    Sema *s;
    Arena *a;
    const HirUnit *hu;
    const char *display, *canon;
    bool relaxed;
    UnitBody *ents = NULL;
    uint32_t nb, i;
    UnitExport *exps = NULL;
    size_t nexp = 0, cap = 0;

    if (!e || !e->u)
        return false;
    prepare_context(e);
    a = e->a;
    if (!a)
        return false;
    e->u = e->u ? e->u : e->unit;
    hu = e->hu ? e->hu : lv_s_unit_hir(e->u);
    e->hu = hu;
    s = emitx_sema(e);
    if (!e->sema && s)
        e->sema = s;
    if (e->o && !e->model && e->o->cfg) {
        LayoutModel *m = arena_alloc(a, sizeof *m);

        layout_model_from(e->o->cfg, m);
        e->model = m;
    }
    e->cfg = e->o ? e->o->cfg : e->cfg;
    e->cc = e->o ? e->o->cc : e->cc;
    if (!e->mono)
        e->mono = mono_new(a, e->o);
    if (e->mono && e->tctx)
        mono_set_tyctx(e->mono, e->tctx);

    display = display_path_of(e, hu);
    canon = canon_path_of(hu, display);
    e->display_path = display;
    relaxed = hu && hu->fp_mode != FPM_STRICT;

    if (!e->cw_main && e->cw)
        e->cw_main = e->cw;
    if (!e->cw_main)
        e->cw_main = make_writer(e, relaxed);
    if (!e->cw_main)
        return false;
    if (relaxed && !e->strict_cw)
        e->strict_cw = make_writer(e, false);
    e->cw_strict = e->strict_cw;
    /* Public globals have external linkage in every unit, not only between
       the two files of a relaxed unit: other units reference them. */
    cw_set_pub_external(e->cw_main, true);
    if (e->strict_cw) {
        cw_set_pub_external(e->strict_cw, true);
        cw_set_fp_contract(e->cw_main, relaxed);
        cw_set_fp_contract(e->strict_cw, false);
    } else if (relaxed) {
        cw_set_fp_contract(e->cw_main, true);
    }
    e->cw = e->cw_main;

    cw_printf(e->cw_main, CW_INCLUDES, "/* Generated by craft. */\n");
    if (e->strict_cw)
        cw_printf(e->strict_cw, CW_INCLUDES, "/* Generated by craft. */\n");
    if (!emit_headers(e))
        return false;
    if (e->strict_cw) {
        Cw *save = e->cw;

        e->cw = e->strict_cw;
        if (!emit_headers(e))
            return false;
        e->cw = save;
    }

    nb = lv_unit_nbodies(e->u);
    {
        uint32_t ninl = lv_unit_ninline(e->u);
        uint32_t total = nb + ninl;

        if (total) {
            ents = arena_alloc(a, (size_t)total * sizeof *ents);
            memset(ents, 0, (size_t)total * sizeof *ents);
            for (i = 0; i < nb; i++) {
                ents[i].body = lv_unit_body(e->u, i);
                ents[i].def = find_body_def(hu, ents[i].body);
            }
            for (i = 0; i < ninl; i++) {
                UnitBody *u = &ents[nb + i];

                u->def = lv_unit_inline_def(e->u, i);
                u->body = lv_unit_inline_body(e->u, i);
                u->imported_inline = true;
            }
            nb = total;
        }
    }
    reachability(e, ents, nb);
    {
        uint32_t ni = 0, capi = 0;

        for (i = 0; i < nb; i++) {
            if (!ents[i].reach || !ents[i].imported_inline || !ents[i].def)
                continue;
            if (ni == capi) {
                uint32_t nc = capi ? capi * 2 : 8;
                const HirDef **nv = arena_alloc(a, (size_t)nc * sizeof *nv);

                if (ni)
                    memcpy(nv, e->inl_defs, (size_t)ni * sizeof *nv);
                e->inl_defs = nv;
                capi = nc;
            }
            e->inl_defs[ni++] = ents[i].def;
        }
        e->ninl_defs = ni;
    }

    cap = (size_t)nb + lv_unit_nstatics(e->u) + 8;
    exps = arena_alloc(a, cap * sizeof *exps);
    if (exps)
        memset(exps, 0, cap * sizeof *exps);

    if (!emit_statics(e, exps, cap, &nexp))
        return false;
    if (!emit_roots_phase(e, ents, nb, exps, cap, &nexp))
        return false;
    if (!emit_instances_phase(e))
        return false;
    (void)canon;

    e->cw = e->cw_main;
    if (out) {
        size_t k;
        CExport *pub = NULL;

        if (nexp) {
            pub = arena_alloc(a, nexp * sizeof *pub);
            for (k = 0; k < nexp; k++)
                pub[k] = exps[k].rec;
        }
        out->cw = e->cw_main;
        out->strict_cw = e->strict_cw;
        out->sum = e->sum;
        out->exports = pub;
        out->nexports = nexp;
    }
    if (e->failed || e->errors > 0)
        return false;
    return true;
}

int emit_unit_lower(const LowerOpts *o, const SirUnit *u, Arena *a, Diags *d,
                    LowerOut *out) {
    Emit e;
    TargetCfg hostcfg;
    const TargetCfg *cfg;
    LayoutModel *model;

    if (!o || !u || !a || !out)
        return 1;
    memset(&e, 0, sizeof e);
    memset(out, 0, sizeof *out);
    cfg = o->cfg;
    if (!cfg) {
        tcfg_host(&hostcfg);
        cfg = &hostcfg;
    }
    model = arena_alloc(a, sizeof *model);
    if (!model)
        return 1;
    layout_model_from(cfg, model);
    e.o = o;
    e.opts = o;
    e.u = u;
    e.unit = u;
    e.a = a;
    e.arena = a;
    e.d = d;
    e.cfg = cfg;
    e.cc = o->cc;
    e.chk = o->chk;
    e.discharged = o->discharged;
    e.discharged_cx = o->discharged_cx;
    e.model = model;
    e.sema = o->chk ? o->chk->sema : NULL;
    e.gen = o->gen;
    e.mono = NULL;
    if (o->chk)
        e.tctx = o->chk->tc;
    if (e.sema && !e.sema_tc)
        e.sema_tc = tc_for_sema(e.sema);
    if (!e.tctx && e.sema_tc)
        e.tctx = e.sema_tc->tctx;
    e.tc = e.tctx;
    if (!emit_unit_run(&e, out))
        return 1;
    if (d && diags_count(d, SEV_ERROR) > 0)
        return 1;
    return 0;
}
