/* Structured C emission for reducible SIR control flow.
 *
 * The SIR builder records the source if/else and loop regions on the body
 * (SirRegion). This pass walks those regions, folds single-use temporaries
 * into their consumers, and emits C `if`/`else`, `while` and `for` with the
 * condition expression directly instead of `switch`/`goto` labels. Anything
 * the pass cannot recover exactly (goto, match/select, defer ladders, drops
 * or irreducible edges) makes it decline, and the flat CFG emitter runs.
 * Trap locations are preserved by rendering every inlined expression with
 * the origin of the SIR statement it came from. */

#include "lower/emit_int.h"
#include "lower/mono.h"

#include <stdio.h>
#include <string.h>

#include "ct/value.h"
#include "syntax/ast.h"

/* ---- expression representation for recovered conditions ---- */

typedef enum { CK_TRUE, CK_FALSE, CK_TEST, CK_NOT, CK_AND, CK_OR, CK_TERN } CondKind;
typedef struct Cond {
    uint8_t kind;
    uint32_t blk;                /* CK_TEST */
    struct Cond *a, *b, *c;
} Cond;

/* ---- structured node tree ---- */

typedef enum {
    SN_STMTS, SN_IF, SN_LOOP, SN_CALL, SN_TERM, SN_BREAK, SN_CONTINUE,
    SN_GUARDS
} SNodeKind;
typedef struct SNode {
    uint8_t kind;
    struct SNode *next;
    Pos pos;
    SirBlock blk;                /* block whose stmts/call/term this is */
    Cond *cond;
    const char *cond_text;
    uint32_t inc_local;          /* SN_LOOP: local incremented in for clause */
    bool has_inc;
    const char *inc_text;
    struct SNode *thenb;
    struct SNode *elseb;
} SNode;

typedef struct Seq {
    SNode *head, *tail;
} Seq;

typedef struct LoopCtx {
    SirBlock header;
    SirBlock cont;
    SirBlock exit;
    struct LoopCtx *outer;
} LoopCtx;

typedef struct UseInfo {
    bool found;
    bool unsafe;
    uint32_t count;
    bool cond_ctx;
    uint32_t stmt_idx;           /* nstmt means the terminator */
} UseInfo;

typedef struct InlineRec {
    bool present;
    bool may_trap;
    uint32_t blk;
    uint32_t si;
    bool cond_ctx;
    const SirRvalue *rv;
} InlineRec;

typedef struct StructCtx {
    Emit *e;
    const SirBody *b;
    Arena *a;
    uint32_t nb, nlocals, nargs;
    uint32_t words;
    uint8_t failed;
    uint8_t *reach;
    uint32_t *succ_off;
    SirBlock *succ_list;
    uint32_t *pred_off;
    SirBlock *pred_list;
    uint64_t *dom;               /* nb sets of words */
    uint8_t *consumed;
    uint8_t **sskip;
    uint8_t *local_mode;
    const char **inl_expr;
    InlineRec *inl;
    uint8_t *inl_has;
    uint8_t *inl_maytrap;
    uint32_t *inl_order;
    uint32_t ninl;
    uint32_t *defcnt;
    uint32_t *usecnt;
    int32_t *reg_of;             /* region index per region head block */
    SNode *root;
    Cond *cn_true, *cn_false;
} StructCtx;

/* ---- small bitset helpers (arena-owned, nb+1 bits) ---- */

static uint64_t *bs_alloc(StructCtx *sc) {
    return arena_alloc(sc->a, (size_t)sc->words * sizeof(uint64_t));
}

static void bs_zero(uint64_t *s, uint32_t words) {
    memset(s, 0, (size_t)words * sizeof(uint64_t));
}

static void bs_set(uint64_t *s, uint32_t i) {
    s[i >> 6] |= UINT64_C(1) << (i & 63u);
}

static bool bs_get(const uint64_t *s, uint32_t i) {
    return (s[i >> 6] >> (i & 63u)) & 1u;
}

static void bs_copy(uint64_t *d, const uint64_t *s, uint32_t words) {
    memcpy(d, s, (size_t)words * sizeof(uint64_t));
}

static void bs_or(uint64_t *d, const uint64_t *s, uint32_t words) {
    uint32_t i;

    for (i = 0; i < words; i++)
        d[i] |= s[i];
}

static void bs_and(uint64_t *d, const uint64_t *s, uint32_t words) {
    uint32_t i;

    for (i = 0; i < words; i++)
        d[i] &= s[i];
}


/* ---- public helpers on Emit ---- */

void emit_struct_clear(Emit *e) {
    if (!e)
        return;
    if (e->stree) {
        StructCtx *sc = (StructCtx *)e->stree;
        Arena *a = sc->a;

        e->stree = NULL;
        arena_free(a);
    }
    e->local_skip = NULL;
    e->nlocal_skip = 0;
    e->inl_expr = NULL;
    e->ninl_expr = 0;
    e->suppress_call_goto = false;
}

bool emit_struct_local_skipped(const Emit *e, uint32_t id) {
    return e && e->local_skip && id < e->nlocal_skip && e->local_skip[id] == 1;
}

bool emit_struct_local_nozero(const Emit *e, uint32_t id) {
    return e && e->local_skip && id < e->nlocal_skip && e->local_skip[id] == 2;
}

const char *emit_inline_expr(const Emit *e, uint32_t id) {
    if (!e || !e->inl_expr || id >= e->ninl_expr)
        return NULL;
    return e->inl_expr[id];
}

/* ---- context helpers ---- */

static const Type *local_ty(StructCtx *sc, uint32_t id) {
    const Type *t;

    if (!sc->b || id >= sc->nlocals)
        return NULL;
    t = (const Type *)lv_body_local_ty(sc->b, id);
    return sc->e->mono ? mono_ty(sc->e->mono, t) : t;
}

static bool local_is_temp(StructCtx *sc, uint32_t id) {
    return id < sc->nlocals &&
           (lv_body_local_flags(sc->b, id) & LF_TEMP) != 0;
}

static bool simple_local_place(const SirPlace *p, uint32_t *id) {
    if (!p || lv_place_base(p) != PB_LOCAL || lv_place_nproj(p) != 0)
        return false;
    if (id)
        *id = lv_place_id(p);
    return true;
}

static bool stmt_skipped(StructCtx *sc, uint32_t blk, uint32_t si) {
    return sc->sskip && blk < sc->nb && sc->sskip[blk] &&
           sc->sskip[blk][si] != 0;
}

static bool stmt_is_storage(const SirStmt *st) {
    uint8_t k = lv_stmt_kind(st);

    return k == ST_STORAGE_LIVE || k == ST_STORAGE_DEAD;
}

static bool block_has_emitted(StructCtx *sc, SirBlock blk) {
    uint32_t i, n;

    if (blk >= sc->nb)
        return false;
    n = lv_block_nstmt(sc->b, blk);
    for (i = 0; i < n; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);

        if (!st || stmt_is_storage(st) || stmt_skipped(sc, blk, i))
            continue;
        return true;
    }
    return false;
}

static SNode *node_new(StructCtx *sc, SNodeKind k) {
    SNode *n = arena_alloc(sc->a, sizeof *n);

    memset(n, 0, sizeof *n);
    n->kind = (uint8_t)k;
    n->blk = SIR_NONE;
    n->inc_local = SIR_NONE;
    return n;
}

static void seq_push(StructCtx *sc, Seq *q, SNode *n) {
    if (!n)
        return;
    (void)sc;
    if (!q->head)
        q->head = q->tail = n;
    else {
        q->tail->next = n;
        q->tail = n;
    }
    while (q->tail->next)
        q->tail = q->tail->next;
}

/* ---- CFG preparation ---- */

static bool build_adj(StructCtx *sc) {
    uint32_t i, nb = sc->nb, total = 0;
    uint32_t *cursor;

    sc->succ_off = arena_alloc(sc->a, ((size_t)nb + 1) * sizeof *sc->succ_off);
    sc->pred_off = arena_alloc(sc->a, ((size_t)nb + 1) * sizeof *sc->pred_off);
    if (!sc->succ_off || !sc->pred_off)
        return false;
    sc->succ_off[0] = 0;
    for (i = 0; i < nb; i++) {
        SirBlock tmp[4];
        uint32_t n = sir_succs(sc->b, i, tmp);

        /* A switch can have more targets than 4; count then fill below. */
        (void)n;
        {
            const SirTerm *t = lv_block_term(sc->b, i);
            uint32_t cnt = 0;

            if (t) {
                switch (lv_term_kind(t)) {
                case TM_GOTO:
                    if (lv_term_goto_target(t) != SIR_NONE &&
                        lv_term_goto_target(t) < nb)
                        cnt = 1;
                    break;
                case TM_SWITCH: {
                    uint32_t ci, nc = lv_term_switch_ncase(t);

                    for (ci = 0; ci < nc; ci++) {
                        SirBlock tg = lv_case_target(lv_term_switch_case(t, ci));

                        if (tg != SIR_NONE && tg < nb)
                            cnt++;
                    }
                    if (lv_term_switch_otherwise(t) != SIR_NONE &&
                        lv_term_switch_otherwise(t) < nb)
                        cnt++;
                    break;
                }
                case TM_CALL: {
                    SirBlock tg = lv_term_call_target(t);

                    if (tg != SIR_NONE && tg < nb)
                        cnt = 1;
                    break;
                }
                default:
                    break;
                }
            }
            sc->succ_off[i + 1] = sc->succ_off[i] + cnt;
        }
    }
    total = sc->succ_off[nb];
    sc->succ_list = total ? arena_alloc(sc->a, (size_t)total * sizeof *sc->succ_list)
                          : NULL;
    if (total && !sc->succ_list)
        return false;
    for (i = 0; i < nb; i++) {
        const SirTerm *t = lv_block_term(sc->b, i);
        uint32_t pos = sc->succ_off[i];

        if (!t)
            continue;
        switch (lv_term_kind(t)) {
        case TM_GOTO: {
            SirBlock tg = lv_term_goto_target(t);

            if (tg != SIR_NONE && tg < nb)
                sc->succ_list[pos++] = tg;
            break;
        }
        case TM_SWITCH: {
            uint32_t ci, nc = lv_term_switch_ncase(t);
            SirBlock ow = lv_term_switch_otherwise(t);

            for (ci = 0; ci < nc; ci++) {
                SirBlock tg = lv_case_target(lv_term_switch_case(t, ci));

                if (tg != SIR_NONE && tg < nb)
                    sc->succ_list[pos++] = tg;
            }
            if (ow != SIR_NONE && ow < nb)
                sc->succ_list[pos++] = ow;
            break;
        }
        case TM_CALL: {
            SirBlock tg = lv_term_call_target(t);

            if (tg != SIR_NONE && tg < nb)
                sc->succ_list[pos++] = tg;
            break;
        }
        default:
            break;
        }
    }
    /* predecessor CSR */
    for (i = 0; i <= nb; i++)
        sc->pred_off[i] = 0;
    for (i = 0; i < total; i++)
        sc->pred_off[sc->succ_list[i] + 1]++;
    for (i = 0; i < nb; i++)
        sc->pred_off[i + 1] += sc->pred_off[i];
    sc->pred_list = total ? arena_alloc(sc->a, (size_t)total * sizeof *sc->pred_list)
                          : NULL;
    if (total && !sc->pred_list)
        return false;
    cursor = arena_alloc(sc->a, (size_t)nb * sizeof *cursor);
    if (nb && !cursor)
        return false;
    for (i = 0; i < nb; i++)
        cursor[i] = sc->pred_off[i];
    for (i = 0; i < nb; i++) {
        uint32_t k;

        for (k = sc->succ_off[i]; k < sc->succ_off[i + 1]; k++)
            sc->pred_list[cursor[sc->succ_list[k]]++] = (SirBlock)i;
    }
    return true;
}

static void compute_reach(StructCtx *sc) {
    SirBlock *stack;
    uint32_t sp = 0;
    SirBlock entry = lv_body_entry(sc->b);

    sc->reach = arena_alloc(sc->a, sc->nb ? sc->nb : 1);
    memset(sc->reach, 0, sc->nb ? sc->nb : 1);
    if (entry == SIR_NONE || entry >= sc->nb)
        return;
    stack = arena_alloc(sc->a, (size_t)sc->nb * sizeof *stack);
    sc->reach[entry] = 1;
    stack[sp++] = entry;
    while (sp) {
        SirBlock v = stack[--sp];
        uint32_t k;

        for (k = sc->succ_off[v]; k < sc->succ_off[v + 1]; k++) {
            SirBlock w = sc->succ_list[k];

            if (!sc->reach[w]) {
                sc->reach[w] = 1;
                stack[sp++] = w;
            }
        }
    }
}

static void compute_dom(StructCtx *sc) {
    uint32_t i, words = sc->words, nreach = 0;
    uint64_t *all = bs_alloc(sc);
    uint64_t *tmp = bs_alloc(sc);
    SirBlock entry = lv_body_entry(sc->b);

    sc->dom = arena_alloc(sc->a, (size_t)sc->nb * words * sizeof(uint64_t));
    bs_zero(all, words);
    for (i = 0; i < sc->nb; i++) {
        if (sc->reach[i]) {
            bs_set(all, i);
            nreach++;
        }
    }
    for (i = 0; i < sc->nb; i++) {
        uint64_t *d = sc->dom + (size_t)i * words;

        if (!sc->reach[i])
            continue;
        bs_zero(d, words);
        if (i == entry)
            bs_set(d, i);
        else
            bs_copy(d, all, words);
    }
    (void)nreach;
    for (;;) {
        bool changed = false;

        for (i = 0; i < sc->nb; i++) {
            uint64_t *d = sc->dom + (size_t)i * words;
            uint32_t k;
            bool first = true;

            if (!sc->reach[i] || i == entry)
                continue;
            bs_zero(tmp, words);
            for (k = sc->pred_off[i]; k < sc->pred_off[i + 1]; k++) {
                SirBlock p = sc->pred_list[k];
                const uint64_t *pd;

                if (!sc->reach[p])
                    continue;
                pd = sc->dom + (size_t)p * words;
                if (first) {
                    bs_copy(tmp, pd, words);
                    first = false;
                } else {
                    bs_and(tmp, pd, words);
                }
            }
            if (first)
                bs_zero(tmp, words);
            bs_set(tmp, i);
            if (memcmp(tmp, d, (size_t)words * sizeof(uint64_t)) != 0) {
                bs_copy(d, tmp, words);
                changed = true;
            }
        }
        if (!changed)
            break;
    }
}

static bool dominates(StructCtx *sc, SirBlock a, SirBlock b) {
    if (a >= sc->nb || b >= sc->nb || !sc->reach[a] || !sc->reach[b])
        return false;
    return bs_get(sc->dom + (size_t)b * sc->words, a);
}

/* Natural loop body for header H (union over all back edges), or false when
 * there is no back edge or the region is irreducible. */
static bool loop_body(StructCtx *sc, SirBlock h, uint64_t *out) {
    uint32_t i, words = sc->words;
    SirBlock *stack;
    uint32_t sp = 0;
    bool any = false;

    bs_zero(out, words);
    if (h >= sc->nb || !sc->reach[h])
        return false;
    bs_set(out, h);
    stack = arena_alloc(sc->a, (size_t)sc->nb * sizeof *stack);
    for (i = sc->pred_off[h]; i < sc->pred_off[h + 1]; i++) {
        SirBlock p = sc->pred_list[i];

        if (!sc->reach[p] || !dominates(sc, h, p))
            continue;
        any = true;
        if (p == h)
            continue;
        if (!bs_get(out, p)) {
            bs_set(out, p);
            stack[sp++] = p;
        }
        while (sp) {
            SirBlock v = stack[--sp];
            uint32_t k;

            for (k = sc->pred_off[v]; k < sc->pred_off[v + 1]; k++) {
                SirBlock q = sc->pred_list[k];

                if (q == h || !sc->reach[q] || bs_get(out, q))
                    continue;
                bs_set(out, q);
                stack[sp++] = q;
            }
        }
    }
    if (!any)
        return false;
    for (i = 0; i < sc->nb; i++) {
        if (!bs_get(out, i) || i == h)
            continue;
        if (!dominates(sc, h, i))
            return false;
    }
    return true;
}

/* ---- statement/rvalue read/use analysis for temp inlining ---- */

static bool inline_ok_ty(const Type *t) {
    if (!t)
        return false;
    t = ty_prune(t);
    if (!t)
        return false;
    if (t->kind == TY_PRIM)
        return t->prim != P_VOID;
    return t->kind == TY_PTR || t->kind == TY_REF || t->kind == TY_MUT;
}

static bool place_has_index(const SirPlace *p) {
    uint32_t i, n = lv_place_nproj(p);

    for (i = 0; i < n; i++)
        if (lv_proj_kind(lv_place_proj(p, i)) == PJ_INDEX)
            return true;
    return false;
}

static bool operand_renderable(const SirOperand *o) {
    uint8_t k;
    const SirPlace *p;

    if (!o)
        return false;
    k = lv_operand_kind(o);
    if (k == SO_CONST)
        return true;
    if (k != SO_COPY && k != SO_MOVE)
        return false;
    p = lv_operand_place(o);
    return p != NULL;
}

static bool rv_may_trap(const SirRvalue *rv) {
    uint32_t i, n;

    if (!rv)
        return false;
    if (lv_rvalue_kind(rv) == RV_REF || lv_rvalue_kind(rv) == RV_LEN ||
        lv_rvalue_kind(rv) == RV_DISCR)
        if (place_has_index(lv_rvalue_place(rv)))
            return true;
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++) {
        const SirOperand *o = lv_rvalue_op(rv, i);
        const SirPlace *p;

        if (!o)
            continue;
        if (lv_operand_kind(o) == SO_COPY || lv_operand_kind(o) == SO_MOVE) {
            p = lv_operand_place(o);
            if (p && place_has_index(p))
                return true;
        }
    }
    return false;
}

static bool rv_renderable(StructCtx *sc, const SirRvalue *rv) {
    uint8_t k;
    uint32_t i, n;
    {
        const Type *ty = (const Type *)lv_rvalue_ty(rv);

        if (!rv)
            return false;
        ty = ty ? (sc->e->mono ? mono_ty(sc->e->mono, ty) : ty) : NULL;
        if (!inline_ok_ty(ty))
            return false;
    }
    k = lv_rvalue_kind(rv);
    if (k == RV_USE) {
        if (lv_rvalue_nops(rv) < 1)
            return false;
        return operand_renderable(lv_rvalue_op(rv, 0));
    }
    if (k == RV_BINARY) {
        uint8_t sub = lv_rvalue_sub(rv);

        if (sub == BIN_DIV || sub == BIN_REM || sub == BIN_SHL || sub == BIN_SHR)
            return false;
        if (sub < BIN_ADD || sub > BIN_LOR)
            return true;         /* unknown op rejected by renderer */
        if (lv_rvalue_nops(rv) < 2)
            return false;
        return operand_renderable(lv_rvalue_op(rv, 0)) &&
               operand_renderable(lv_rvalue_op(rv, 1));
    }
    if (k == RV_UNARY) {
        uint8_t sub = lv_rvalue_sub(rv);

        if (sub != UN_NEG && sub != UN_NOT && sub != UN_BITNOT)
            return false;
        if (lv_rvalue_nops(rv) < 1)
            return false;
        return operand_renderable(lv_rvalue_op(rv, 0));
    }
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++)
        (void)lv_rvalue_op(rv, i);
    return false;
}

static bool rv_uses_local(const SirRvalue *rv, uint32_t id) {
    uint32_t i, j, n;

    if (!rv)
        return false;
    if (lv_rvalue_kind(rv) == RV_REF || lv_rvalue_kind(rv) == RV_LEN ||
        lv_rvalue_kind(rv) == RV_DISCR) {
        const SirPlace *p = lv_rvalue_place(rv);

        if (p) {
            if (lv_place_base(p) == PB_LOCAL && lv_place_id(p) == id)
                return true;
            for (j = 0; j < lv_place_nproj(p); j++) {
                const SirProj *pr = lv_place_proj(p, j);

                if (lv_proj_kind(pr) == PJ_INDEX && lv_proj_key(pr) == id)
                    return true;
            }
        }
    }
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++) {
        const SirOperand *o = lv_rvalue_op(rv, i);
        const SirPlace *p;

        if (!o || (lv_operand_kind(o) != SO_COPY && lv_operand_kind(o) != SO_MOVE))
            continue;
        p = lv_operand_place(o);
        if (!p)
            continue;
        if (lv_place_base(p) == PB_LOCAL && lv_place_id(p) == id)
            return true;
        for (j = 0; j < lv_place_nproj(p); j++) {
            const SirProj *pr = lv_place_proj(p, j);

            if (lv_proj_kind(pr) == PJ_INDEX && lv_proj_key(pr) == id)
                return true;
        }
    }
    return false;
}

static void count_place(StructCtx *sc, const SirPlace *p, bool write_root) {
    uint32_t i, n;

    if (!p)
        return;
    if (lv_place_base(p) == PB_LOCAL) {
        uint32_t id = lv_place_id(p);

        if (id < sc->nlocals) {
            if (lv_place_nproj(p) == 0) {
                if (write_root)
                    sc->defcnt[id]++;
                else
                    sc->usecnt[id]++;
            } else {
                sc->usecnt[id]++;
                if (write_root)
                    sc->defcnt[id]++;
            }
        }
    }
    n = lv_place_nproj(p);
    for (i = 0; i < n; i++) {
        const SirProj *pr = lv_place_proj(p, i);

        if (pr && lv_proj_kind(pr) == PJ_INDEX) {
            uint32_t key = lv_proj_key(pr);

            if (key != SIR_NONE && key < sc->nlocals)
                sc->usecnt[key]++;
        }
    }
}

static void count_operand(StructCtx *sc, const SirOperand *o) {
    if (!o)
        return;
    if (lv_operand_kind(o) == SO_COPY || lv_operand_kind(o) == SO_MOVE)
        count_place(sc, lv_operand_place(o), false);
}

static void count_rvalue(StructCtx *sc, const SirRvalue *rv) {
    uint32_t i, n;
    uint8_t k;

    if (!rv)
        return;
    k = lv_rvalue_kind(rv);
    if (k == RV_REF || k == RV_LEN || k == RV_DISCR)
        count_place(sc, lv_rvalue_place(rv), false);
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++)
        count_operand(sc, lv_rvalue_op(rv, i));
}

static void count_all(StructCtx *sc) {
    uint32_t blk, si;

    sc->defcnt = arena_alloc(sc->a, (size_t)sc->nlocals * sizeof *sc->defcnt);
    sc->usecnt = arena_alloc(sc->a, (size_t)sc->nlocals * sizeof *sc->usecnt);
    memset(sc->defcnt, 0, (size_t)sc->nlocals * sizeof *sc->defcnt);
    memset(sc->usecnt, 0, (size_t)sc->nlocals * sizeof *sc->usecnt);
    for (blk = 0; blk < sc->nb; blk++) {
        const SirTerm *t = lv_block_term(sc->b, blk);
        uint32_t n = lv_block_nstmt(sc->b, blk);

        for (si = 0; si < n; si++) {
            const SirStmt *st = lv_block_stmt(sc->b, blk, si);
            uint8_t k;

            if (!st)
                continue;
            k = lv_stmt_kind(st);
            if (k == ST_ASSIGN) {
                count_place(sc, lv_stmt_assign_dst(st), true);
                count_rvalue(sc, lv_stmt_rvalue(st));
            } else if (k == ST_DROP || k == ST_FREE || k == ST_CONSUME) {
                count_place(sc, lv_stmt_place(st), false);
            }
        }
        if (!t)
            continue;
        switch (lv_term_kind(t)) {
        case TM_SWITCH:
            count_operand(sc, lv_term_switch_discr(t));
            break;
        case TM_CALL: {
            const SirCallee *cal = lv_term_call_callee(t);
            uint32_t ai, an = lv_term_call_nargs(t);

            if (cal)
                count_operand(sc, lv_callee_fnval(cal));
            for (ai = 0; ai < an; ai++)
                count_operand(sc, lv_term_call_arg(t, ai));
            count_place(sc, lv_term_call_dest(t), true);
            break;
        }
        case TM_TRAP:
            count_operand(sc, lv_term_trap_msg(t));
            break;
        default:
            break;
        }
    }
}

/* Scan one place for occurrences of TMP. MODE: 0 = read operand,
 * 1 = write destination, 2 = address/place-taking (base use unsafe). */
static void scan_place_use(StructCtx *sc, const SirPlace *p, uint32_t tmp,
                           int mode, UseInfo *ui) {
    uint32_t i, n;

    (void)sc;
    if (!p)
        return;
    if (lv_place_base(p) == PB_LOCAL && lv_place_id(p) == tmp) {
        if (mode == 1 && lv_place_nproj(p) == 0) {
            /* another write, not a use */
        } else if (lv_place_nproj(p) == 0 && mode != 2) {
            ui->count++;
            if (!ui->found) {
                ui->found = true;
                ui->cond_ctx = false;
            }
        } else {
            ui->count++;
            ui->unsafe = true;
        }
    }
    n = lv_place_nproj(p);
    for (i = 0; i < n; i++) {
        const SirProj *pr = lv_place_proj(p, i);

        if (pr && lv_proj_kind(pr) == PJ_INDEX && lv_proj_key(pr) == tmp) {
            ui->count++;
            if (!ui->found) {
                ui->found = true;
                ui->cond_ctx = false;
            }
        }
    }
}

static void scan_operand_use(StructCtx *sc, const SirOperand *o, uint32_t tmp,
                             UseInfo *ui) {
    if (!o)
        return;
    if (lv_operand_kind(o) == SO_COPY || lv_operand_kind(o) == SO_MOVE)
        scan_place_use(sc, lv_operand_place(o), tmp, 0, ui);
}

static void scan_rvalue_use(StructCtx *sc, const SirRvalue *rv, uint32_t tmp,
                            UseInfo *ui) {
    uint32_t i, n;
    uint8_t k;

    if (!rv)
        return;
    k = lv_rvalue_kind(rv);
    if (k == RV_REF || k == RV_LEN || k == RV_DISCR)
        scan_place_use(sc, lv_rvalue_place(rv), tmp, 2, ui);
    n = lv_rvalue_nops(rv);
    for (i = 0; i < n; i++)
        scan_operand_use(sc, lv_rvalue_op(rv, i), tmp, ui);
}

static void scan_stmt_use(StructCtx *sc, const SirStmt *st, uint32_t tmp,
                          UseInfo *ui) {
    uint8_t k;

    if (!st)
        return;
    k = lv_stmt_kind(st);
    if (k == ST_ASSIGN) {
        scan_place_use(sc, lv_stmt_assign_dst(st), tmp, 1, ui);
        scan_rvalue_use(sc, lv_stmt_rvalue(st), tmp, ui);
    } else if (k == ST_DROP || k == ST_FREE || k == ST_CONSUME) {
        scan_place_use(sc, lv_stmt_place(st), tmp, 2, ui);
    }
}

static void scan_term_use(StructCtx *sc, const SirTerm *t, uint32_t tmp,
                          UseInfo *ui) {
    if (!t)
        return;
    switch (lv_term_kind(t)) {
    case TM_SWITCH: {
        const SirOperand *d = lv_term_switch_discr(t);

        if (d && (lv_operand_kind(d) == SO_COPY || lv_operand_kind(d) == SO_MOVE)) {
            const SirPlace *p = lv_operand_place(d);
            uint32_t before = ui->count;

            scan_place_use(sc, p, tmp, 0, ui);
            if (ui->count > before && simple_local_place(p, NULL) &&
                lv_place_id(p) == tmp) {
                ui->cond_ctx = true;
            }
        }
        break;
    }
    case TM_CALL: {
        const SirCallee *cal = lv_term_call_callee(t);
        uint32_t i, n = lv_term_call_nargs(t);

        if (cal)
            scan_operand_use(sc, lv_callee_fnval(cal), tmp, ui);
        for (i = 0; i < n; i++)
            scan_operand_use(sc, lv_term_call_arg(t, i), tmp, ui);
        scan_place_use(sc, lv_term_call_dest(t), tmp, 1, ui);
        break;
    }
    case TM_TRAP:
        scan_operand_use(sc, lv_term_trap_msg(t), tmp, ui);
        break;
    default:
        break;
    }
}

static bool find_use_after(StructCtx *sc, uint32_t blk, uint32_t si,
                           uint32_t tmp, UseInfo *ui) {
    uint32_t i, n;

    memset(ui, 0, sizeof *ui);
    n = lv_block_nstmt(sc->b, blk);
    for (i = si + 1; i < n; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);
        uint32_t before = ui->count;

        if (!st || stmt_is_storage(st))
            continue;
        scan_stmt_use(sc, st, tmp, ui);
        if (ui->count > before && ui->stmt_idx == 0 && ui->count == 1)
            ui->stmt_idx = i;
    }
    if (ui->count == 0) {
        uint32_t before = ui->count;

        scan_term_use(sc, lv_block_term(sc->b, blk), tmp, ui);
        if (ui->count > before && ui->count == 1)
            ui->stmt_idx = n;
    }
    if (ui->count != 1 || ui->unsafe || !ui->found)
        return false;
    return ui->stmt_idx > si;
}

static bool intervening_ok(StructCtx *sc, uint32_t blk, uint32_t si,
                           uint32_t use_idx, const SirRvalue *rv) {
    uint32_t i;

    for (i = si + 1; i < use_idx; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);
        uint8_t k;
        const SirPlace *dst;

        if (!st || stmt_is_storage(st) || stmt_skipped(sc, blk, i))
            continue;
        k = lv_stmt_kind(st);
        if (k != ST_ASSIGN)
            return false;
        dst = lv_stmt_assign_dst(st);
        if (!dst || !simple_local_place(dst, NULL))
            return false;
        {
            uint32_t did = lv_place_id(dst);

            if (!local_is_temp(sc, did))
                return false;
            if (rv_uses_local(rv, did))
                return false;
        }
    }
    return true;
}

static bool operand_trap_other(StructCtx *sc, const SirOperand *o,
                               uint32_t tmp) {
    const SirPlace *p;
    uint32_t id = SIR_NONE;

    if (!o)
        return false;
    if (lv_operand_kind(o) != SO_COPY && lv_operand_kind(o) != SO_MOVE)
        return false;
    p = lv_operand_place(o);
    if (!p)
        return false;
    if (place_has_index(p))
        return true;
    if (simple_local_place(p, &id) && id != tmp && sc->inl_has[id] &&
        sc->inl_maytrap[id])
        return true;
    return false;
}

static bool consumer_has_other_trap(StructCtx *sc, uint32_t blk,
                                    uint32_t use_idx, uint32_t tmp) {
    if (use_idx >= lv_block_nstmt(sc->b, blk)) {
        const SirTerm *t = lv_block_term(sc->b, blk);

        /* A condition test consumes only the candidate comparison. */
        return !t || lv_term_kind(t) != TM_SWITCH;
    }
    {
        const SirStmt *st = lv_block_stmt(sc->b, blk, use_idx);
        const SirPlace *dst;
        const SirRvalue *rv;
        uint8_t rk;
        uint32_t i, n;

        if (!st || lv_stmt_kind(st) != ST_ASSIGN)
            return true;
        dst = lv_stmt_assign_dst(st);
        if (dst && place_has_index(dst))
            return true;
        rv = lv_stmt_rvalue(st);
        if (!rv)
            return true;
        rk = lv_rvalue_kind(rv);
        if (rk != RV_USE && rk != RV_BINARY && rk != RV_UNARY)
            return true;
        if (rk == RV_BINARY) {
            uint8_t sub = lv_rvalue_sub(rv);

            if (sub == BIN_DIV || sub == BIN_REM ||
                sub == BIN_SHL || sub == BIN_SHR)
                return true;
        }
        n = lv_rvalue_nops(rv);
        for (i = 0; i < n; i++)
            if (operand_trap_other(sc, lv_rvalue_op(rv, i), tmp))
                return true;
        return false;
    }
}

static void decide_inlining(StructCtx *sc) {
    uint32_t blk, si;

    sc->inl = arena_alloc(sc->a, (size_t)sc->nlocals * sizeof *sc->inl);
    memset(sc->inl, 0, (size_t)sc->nlocals * sizeof *sc->inl);
    sc->inl_has = arena_alloc(sc->a, sc->nlocals ? sc->nlocals : 1);
    memset(sc->inl_has, 0, sc->nlocals ? sc->nlocals : 1);
    sc->inl_maytrap = arena_alloc(sc->a, sc->nlocals ? sc->nlocals : 1);
    memset(sc->inl_maytrap, 0, sc->nlocals ? sc->nlocals : 1);
    sc->inl_order = arena_alloc(sc->a, (size_t)sc->nlocals * sizeof *sc->inl_order);
    sc->inl_expr = arena_alloc(sc->a, (size_t)sc->nlocals * sizeof *sc->inl_expr);
    memset(sc->inl_expr, 0, (size_t)sc->nlocals * sizeof *sc->inl_expr);
    sc->ninl = 0;
    for (blk = 0; blk < sc->nb; blk++) {
        uint32_t n = lv_block_nstmt(sc->b, blk);

        for (si = 0; si < n; si++) {
            const SirStmt *st = lv_block_stmt(sc->b, blk, si);
            uint32_t tmp = SIR_NONE;
            const SirPlace *dst;
            const SirRvalue *rv;
            UseInfo ui;

            if (!st || lv_stmt_kind(st) != ST_ASSIGN)
                continue;
            dst = lv_stmt_assign_dst(st);
            if (!simple_local_place(dst, &tmp))
                continue;
            if (!local_is_temp(sc, tmp) || !inline_ok_ty(local_ty(sc, tmp)))
                continue;
            if (sc->defcnt[tmp] != 1 || sc->usecnt[tmp] != 1)
                continue;
            if (sc->inl_has[tmp])
                continue;
            rv = lv_stmt_rvalue(st);
            if (!rv_renderable(sc, rv))
                continue;
            if (!find_use_after(sc, blk, si, tmp, &ui))
                continue;
            if (!intervening_ok(sc, blk, si, ui.stmt_idx, rv))
                continue;
            {
                bool traps = rv_may_trap(rv);

                if (traps && consumer_has_other_trap(sc, blk, ui.stmt_idx, tmp))
                    continue;
                sc->inl[tmp].may_trap = traps;
                sc->inl_maytrap[tmp] = traps ? 1 : 0;
            }
            sc->inl_has[tmp] = 1;
            sc->inl[tmp].present = true;
            sc->inl[tmp].blk = blk;
            sc->inl[tmp].si = si;
            sc->inl[tmp].cond_ctx = ui.cond_ctx;
            sc->inl[tmp].rv = rv;
            sc->inl_order[sc->ninl++] = tmp;
            sc->sskip[blk][si] = 1;
            sc->local_mode[tmp] = 1;
        }
    }
}

/* ---- condition recovery ---- */

static Cond *cond_new(StructCtx *sc, CondKind k, uint32_t blk,
                      Cond *a, Cond *b, Cond *c) {
    Cond *n = arena_alloc(sc->a, sizeof *n);

    n->kind = (uint8_t)k;
    n->blk = blk;
    n->a = a;
    n->b = b;
    n->c = c;
    return n;
}

static bool cond_is_true(const Cond *c) {
    return c && c->kind == CK_TRUE;
}

static bool cond_is_false(const Cond *c) {
    return c && c->kind == CK_FALSE;
}

static Cond *cond_not(StructCtx *sc, Cond *a) {
    return cond_new(sc, CK_NOT, SIR_NONE, a, NULL, NULL);
}

static Cond *cond_and(StructCtx *sc, Cond *a, Cond *b) {
    return cond_new(sc, CK_AND, SIR_NONE, a, b, NULL);
}

static Cond *cond_or(StructCtx *sc, Cond *a, Cond *b) {
    return cond_new(sc, CK_OR, SIR_NONE, a, b, NULL);
}

typedef struct CondBuild {
    StructCtx *sc;
    SirBlock t, f;
    uint8_t origin;
    bool allow_root_preamble;
    uint32_t root;
    Cond **memo;
    uint8_t *state;
    uint32_t *visited;
    uint32_t nvis;
    uint32_t vcap;
} CondBuild;

static Cond *cond_rec(CondBuild *cb, uint32_t blk) {
    StructCtx *sc = cb->sc;
    const SirTerm *t;
    struct Cond *res;
    SirBlock on_true, on_false;
    Cond *ct, *ft;
    bool is_root = (blk == cb->root);

    if (blk == cb->t)
        return sc->cn_true;
    if (blk == cb->f)
        return sc->cn_false;
    if (blk >= sc->nb || !sc->reach[blk]) {
        sc->failed = 1;
        return NULL;
    }
    if (cb->state[blk] == 1) {
        sc->failed = 1;
        return NULL;
    }
    if (cb->state[blk] == 2)
        return cb->memo[blk];
    if (!is_root && sc->consumed[blk]) {
        sc->failed = 1;
        return NULL;
    }
    if (sc->reg_of[blk] >= 0 && !is_root) {
        sc->failed = 1;
        return NULL;
    }
    t = lv_block_term(sc->b, blk);
    if (!t || lv_term_kind(t) != TM_SWITCH || lv_term_switch_ncase(t) != 1) {
        sc->failed = 1;
        return NULL;
    }
    {
        const SirCase *cs = lv_term_switch_case(t, 0);

        if (!cs || lv_case_value(cs) != 1) {
            sc->failed = 1;
            return NULL;
        }
        on_true = lv_case_target(cs);
        on_false = lv_term_switch_otherwise(t);
    }
    if (on_true == SIR_NONE || on_false == SIR_NONE) {
        sc->failed = 1;
        return NULL;
    }
    if (lv_term_switch_origin(t) != cb->origin) {
        sc->failed = 1;
        return NULL;
    }
    if (block_has_emitted(sc, blk) && !(is_root && cb->allow_root_preamble)) {
        sc->failed = 1;
        return NULL;
    }
    cb->state[blk] = 1;
    if (cb->nvis < cb->vcap)
        cb->visited[cb->nvis++] = blk;
    else {
        sc->failed = 1;
        return NULL;
    }
    ct = cond_rec(cb, on_true);
    if (!ct || sc->failed)
        return NULL;
    ft = cond_rec(cb, on_false);
    if (!ft || sc->failed)
        return NULL;
    {
        Cond *e = cond_new(sc, CK_TEST, blk, NULL, NULL, NULL);

        if (cond_is_true(ct) && cond_is_false(ft))
            res = e;
        else if (cond_is_false(ct) && cond_is_true(ft))
            res = cond_not(sc, e);
        else if (cond_is_false(ft))
            res = cond_and(sc, e, ct);
        else if (cond_is_true(ct))
            res = cond_or(sc, e, ft);
        else if (cond_is_true(ft))
            res = cond_or(sc, cond_not(sc, e), ct);
        else
            res = cond_new(sc, CK_TERN, SIR_NONE, e, ct, ft);
    }
    cb->state[blk] = 2;
    cb->memo[blk] = res;
    return res;
}

static Cond *extract_condition(StructCtx *sc, SirBlock root, SirBlock t,
                               SirBlock f, uint8_t origin,
                               bool allow_root_preamble) {
    CondBuild cb;
    Cond *c;
    uint32_t i;
    uint64_t *vis = bs_alloc(sc);

    memset(&cb, 0, sizeof cb);
    cb.sc = sc;
    cb.t = t;
    cb.f = f;
    cb.origin = origin;
    cb.allow_root_preamble = allow_root_preamble;
    cb.root = root;
    cb.memo = arena_alloc(sc->a, (size_t)sc->nb * sizeof *cb.memo);
    cb.state = arena_alloc(sc->a, sc->nb ? sc->nb : 1);
    cb.visited = arena_alloc(sc->a, (size_t)sc->nb * sizeof *cb.visited);
    memset(cb.memo, 0, (size_t)sc->nb * sizeof *cb.memo);
    memset(cb.state, 0, sc->nb ? sc->nb : 1);
    cb.vcap = sc->nb;
    c = cond_rec(&cb, root);
    if (!c || sc->failed || cb.nvis == 0)
        return NULL;
    bs_zero(vis, sc->words);
    for (i = 0; i < cb.nvis; i++)
        bs_set(vis, cb.visited[i]);
    /* Every predecessor of an internal test block must be in the condition
       subgraph; the root may have outside predecessors. */
    for (i = 0; i < cb.nvis; i++) {
        uint32_t v = cb.visited[i];
        uint32_t k;

        if (v == root || v >= sc->nb)
            continue;
        for (k = sc->pred_off[v]; k < sc->pred_off[v + 1]; k++) {
            SirBlock p = sc->pred_list[k];

            if (!bs_get(vis, p)) {
                sc->failed = 1;
                return NULL;
            }
        }
    }
    for (i = 0; i < cb.nvis; i++) {
        uint32_t v = cb.visited[i];

        if (v == root)
            continue;
        if (sc->consumed[v]) {
            sc->failed = 1;
            return NULL;
        }
        sc->consumed[v] = 1;
    }
    return c;
}

/* ---- region map / builder ---- */

static void build_region_map(StructCtx *sc) {
    uint32_t i;

    sc->reg_of = arena_alloc(sc->a, (size_t)sc->nb * sizeof *sc->reg_of);
    for (i = 0; i < sc->nb; i++)
        sc->reg_of[i] = -1;
    for (i = 0; i < sc->b->nregions; i++) {
        const SirRegion *r = &sc->b->regions[i];

        if (!r || r->head == SIR_NONE || r->head >= sc->nb)
            continue;
        if (sc->reg_of[r->head] >= 0) {
            sc->reg_of[r->head] = -2;    /* conflicting provenance */
            continue;
        }
        sc->reg_of[r->head] = (int32_t)i;
    }
}

static bool term_is_switch_bool(const SirTerm *t) {
    const SirCase *cs;

    if (!t || lv_term_kind(t) != TM_SWITCH || lv_term_switch_ncase(t) != 1)
        return false;
    cs = lv_term_switch_case(t, 0);
    if (!cs || lv_case_value(cs) != 1 || lv_case_target(cs) == SIR_NONE)
        return false;
    if (lv_term_switch_otherwise(t) == SIR_NONE)
        return false;
    return true;
}

static SNode *build_region(StructCtx *sc, SirBlock entry, uint64_t *stop,
                           SirBlock fall, LoopCtx *loop, bool *ok);

static void append_transition(StructCtx *sc, Seq *seq, uint32_t from_blk,
                              SirBlock target, uint64_t *stop, SirBlock fall,
                              LoopCtx *loop, bool *ok, SirBlock *next) {
    const SirTerm *t = lv_block_term(sc->b, from_blk);
    Pos pos = t ? lv_origin_pos(lv_term_origin(t)) : (Pos){0, 0};

    *next = SIR_NONE;
    if (target == SIR_NONE)
        return;
    if (target == fall)
        return;
    if (loop && target == loop->cont) {
        SNode *n = node_new(sc, SN_CONTINUE);

        n->pos = pos;
        seq_push(sc, seq, n);
        return;
    }
    if (loop && target == loop->exit) {
        SNode *n = node_new(sc, SN_BREAK);

        n->pos = pos;
        seq_push(sc, seq, n);
        return;
    }
    if (loop && loop->outer) {
        LoopCtx *o;

        for (o = loop->outer; o; o = o->outer) {
            if (target == o->cont || target == o->exit) {
                *ok = false;
                return;
            }
        }
    }
    if (stop && bs_get(stop, target)) {
        *ok = false;
        return;
    }
    if (target >= sc->nb || sc->consumed[target]) {
        *ok = false;
        return;
    }
    *next = target;
}

static bool is_explicit_goto(const SirTerm *t) {
    Pos p;

    if (!t || lv_term_kind(t) != TM_GOTO)
        return false;
    p = lv_origin_pos(lv_term_origin(t));
    return p.file != 0;
}

static bool stmt_is_add_one(StructCtx *sc, const SirStmt *st, uint32_t *var) {
    const SirPlace *dst;
    const SirRvalue *rv, *eff;
    uint32_t v = SIR_NONE;
    const SirOperand *o0, *o1;
    uint32_t k;
    const SirPlace *p0;

    if (!st || lv_stmt_kind(st) != ST_ASSIGN)
        return false;
    dst = lv_stmt_assign_dst(st);
    if (!simple_local_place(dst, &v))
        return false;
    if (em_int_kind(local_ty(sc, v)) == IK_COUNT)
        return false;
    rv = lv_stmt_rvalue(st);
    eff = rv;
    if (rv && lv_rvalue_kind(rv) == RV_USE && lv_rvalue_nops(rv) >= 1) {
        const SirOperand *op = lv_rvalue_op(rv, 0);
        const SirPlace *pp = op ? lv_operand_place(op) : NULL;
        uint32_t src = SIR_NONE;

        if (op && (lv_operand_kind(op) == SO_COPY || lv_operand_kind(op) == SO_MOVE) &&
            simple_local_place(pp, &src) && sc->inl_has[src])
            eff = sc->inl[src].rv;
    }
    if (!eff || lv_rvalue_kind(eff) != RV_BINARY ||
        lv_rvalue_sub(eff) != BIN_ADD || lv_rvalue_nops(eff) < 2)
        return false;
    o0 = lv_rvalue_op(eff, 0);
    o1 = lv_rvalue_op(eff, 1);
    p0 = o0 ? lv_operand_place(o0) : NULL;
    if (!o0 || (lv_operand_kind(o0) != SO_COPY && lv_operand_kind(o0) != SO_MOVE) ||
        !simple_local_place(p0, &k) || k != v)
        return false;
    if (!o1 || lv_operand_kind(o1) != SO_CONST)
        return false;
    {
        const CtVal *cv = lv_operand_const(o1);

        if (!cv || cv->k != CV_INT || cv->as.i != 1)
            return false;
    }
    if (var)
        *var = v;
    return true;
}

/* The whole block is a single increment statement (used by a separate
   cfor/range step block). */
static bool latch_whole_increment(StructCtx *sc, SirBlock blk, uint32_t *var) {
    uint32_t i, n = lv_block_nstmt(sc->b, blk);
    int count = 0;
    const SirTerm *t = lv_block_term(sc->b, blk);
    uint32_t v = SIR_NONE;

    if (!t || lv_term_kind(t) != TM_GOTO)
        return false;
    for (i = 0; i < n; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);

        if (!st || stmt_is_storage(st) || stmt_skipped(sc, blk, i))
            continue;
        if (!stmt_is_add_one(sc, st, &v))
            return false;
        count++;
    }
    if (count != 1)
        return false;
    *var = v;
    return true;
}

/* The block's last emitted statement is `v = v + 1`; it can move to the C
   for increment (and is marked skipped). Returns false without changing
   anything when the block does not end in that shape. */
static bool latch_trailing_increment(StructCtx *sc, SirBlock blk, uint32_t *var) {
    uint32_t i, n = lv_block_nstmt(sc->b, blk);
    uint32_t last = SIR_NONE;
    const SirTerm *t = lv_block_term(sc->b, blk);
    uint32_t v = SIR_NONE;

    if (!t || lv_term_kind(t) != TM_GOTO)
        return false;
    for (i = 0; i < n; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);

        if (!st || stmt_is_storage(st) || stmt_skipped(sc, blk, i))
            continue;
        last = i;
    }
    if (last == SIR_NONE)
        return false;
    if (!stmt_is_add_one(sc, lv_block_stmt(sc->b, blk, last), &v))
        return false;
    sc->sskip[blk][last] = 1;
    *var = v;
    return true;
}

static void trim_tail_continue(SNode **head) {
    SNode *p, *last;

    if (!head || !*head)
        return;
    p = *head;
    last = p;
    while (last->next) {
        p = last;
        last = last->next;
    }
    if (last->kind == SN_CONTINUE) {
        if (last == *head)
            *head = NULL;
        else
            p->next = NULL;
        return;
    }
    if (last->kind == SN_IF) {
        trim_tail_continue(&last->thenb);
        trim_tail_continue(&last->elseb);
    }
}

static SNode *build_if_region(StructCtx *sc, SirBlock blk, const SirRegion *reg,
                              uint64_t *stop, LoopCtx *loop, bool *ok,
                              SirBlock *next) {
    Seq seq;
    SNode *ifn;
    Cond *cond;
    SirBlock t = reg->thenb;
    SirBlock f = reg->has_else ? reg->elseb : reg->join;
    SirBlock join = reg->join;
    uint64_t *child_stop;
    const SirTerm *term = lv_block_term(sc->b, blk);

    memset(&seq, 0, sizeof seq);
    *next = SIR_NONE;
    if (!term_is_switch_bool(term) || lv_term_switch_origin(term) != SW_IF) {
        *ok = false;
        return NULL;
    }
    if (block_has_emitted(sc, blk)) {
        SNode *st = node_new(sc, SN_STMTS);

        st->blk = blk;
        seq_push(sc, &seq, st);
    }
    {
        SNode *g = node_new(sc, SN_GUARDS);

        g->blk = blk;
        seq_push(sc, &seq, g);
    }
    sc->consumed[blk] = 1;
    cond = extract_condition(sc, blk, t, f, SW_IF, true);
    if (!cond) {
        *ok = false;
        return NULL;
    }
    ifn = node_new(sc, SN_IF);
    ifn->pos = lv_origin_pos(lv_term_origin(term));
    ifn->cond = cond;
    child_stop = bs_alloc(sc);
    bs_zero(child_stop, sc->words);
    if (stop)
        bs_or(child_stop, stop, sc->words);
    if (join != SIR_NONE && join < sc->nb)
        bs_set(child_stop, join);
    if (t != join && t != SIR_NONE && sc->reach[t]) {
        if (sc->consumed[t]) {
            *ok = false;
            return NULL;
        }
        ifn->thenb = build_region(sc, t, child_stop, join, loop, ok);
        if (!*ok)
            return NULL;
    }
    if (reg->has_else && f != join && f != SIR_NONE && sc->reach[f]) {
        if (sc->consumed[f]) {
            *ok = false;
            return NULL;
        }
        ifn->elseb = build_region(sc, f, child_stop, join, loop, ok);
        if (!*ok)
            return NULL;
    }
    seq_push(sc, &seq, ifn);
    if (join != SIR_NONE && join < sc->nb && sc->reach[join]) {
        if (!(loop && join == loop->cont))
            *next = join;
    }
    return seq.head;
}

static SNode *build_loop_region(StructCtx *sc, SirBlock blk, const SirRegion *reg,
                                uint64_t *stop, LoopCtx *loop, bool *ok,
                                SirBlock *next) {
    SNode *ln;
    Cond *cond;
    const SirTerm *term = lv_block_term(sc->b, blk);
    uint64_t *lnodes = bs_alloc(sc);
    SirBlock head = blk;
    SirBlock body = reg->thenb;
    SirBlock exit = reg->exit;
    SirBlock cont = reg->elseb;
    bool separate_step = (cont != SIR_NONE && cont != head);
    uint32_t var = SIR_NONE;
    bool peeled = false;
    SirBlock in_preds[4];
    uint32_t npred = 0;
    uint32_t i;

    *next = SIR_NONE;
    if (!term_is_switch_bool(term) || lv_term_switch_origin(term) != reg->origin) {
        *ok = false;
        return NULL;
    }
    if (block_has_emitted(sc, blk)) {
        *ok = false;
        return NULL;
    }
    if (body == SIR_NONE || exit == SIR_NONE || body >= sc->nb || exit >= sc->nb) {
        *ok = false;
        return NULL;
    }
    if (!loop_body(sc, head, lnodes)) {
        *ok = false;
        return NULL;
    }
    if (!bs_get(lnodes, body) || bs_get(lnodes, exit)) {
        *ok = false;
        return NULL;
    }
    /* Every edge leaving the loop must go to its condition exit; break and
       the false condition edge are the only allowed outside targets. */
    for (i = 0; i < sc->nb; i++) {
        uint32_t k;

        if (!bs_get(lnodes, i))
            continue;
        for (k = sc->succ_off[i]; k < sc->succ_off[i + 1]; k++) {
            SirBlock s = sc->succ_list[k];

            if (!bs_get(lnodes, s) && s != exit) {
                *ok = false;
                return NULL;
            }
        }
    }
    sc->consumed[blk] = 1;
    cond = extract_condition(sc, head, body, exit, reg->origin, false);
    if (!cond) {
        *ok = false;
        return NULL;
    }
    /* In-loop predecessors of the header. */
    for (i = sc->pred_off[head]; i < sc->pred_off[head + 1]; i++) {
        SirBlock p = sc->pred_list[i];

        if (!bs_get(lnodes, p))
            continue;
        if (npred < sizeof in_preds / sizeof in_preds[0])
            in_preds[npred] = p;
        npred++;
    }
    if (separate_step) {
        if (npred != 1 || in_preds[0] != cont ||
            !latch_whole_increment(sc, cont, &var)) {
            *ok = false;
            return NULL;
        }
        peeled = true;
    } else if (npred == 1 && in_preds[0] != head) {
        SirBlock l = in_preds[0];

        if (latch_whole_increment(sc, l, &var)) {
            peeled = true;
            cont = l;
        } else if (latch_trailing_increment(sc, l, &var)) {
            peeled = true;
            cont = head;             /* trailing stmt moved to for clause */
        }
    }
    ln = node_new(sc, SN_LOOP);
    ln->pos = lv_origin_pos(lv_term_origin(term));
    ln->cond = cond;
    if (peeled) {
        ln->has_inc = true;
        ln->inc_local = var;
        if (cont != head)
            sc->consumed[cont] = 1;
    }
    {
        LoopCtx lc;

        memset(&lc, 0, sizeof lc);
        lc.header = head;
        lc.cont = cont;              /* peeled whole block or header */
        lc.exit = exit;
        lc.outer = loop;
        if (body != lc.cont) {
            uint64_t *body_stop = bs_alloc(sc);

            bs_zero(body_stop, sc->words);
            if (stop)
                bs_or(body_stop, stop, sc->words);
            ln->thenb = build_region(sc, body, body_stop, SIR_NONE, &lc, ok);
            if (!*ok)
                return NULL;
            trim_tail_continue(&ln->thenb);
        }
    }
    if (exit < sc->nb && sc->reach[exit])
        *next = exit;
    return ln;
}

static SNode *build_region(StructCtx *sc, SirBlock entry, uint64_t *stop,
                           SirBlock fall, LoopCtx *loop, bool *ok) {
    Seq seq;
    SirBlock cur = entry;

    memset(&seq, 0, sizeof seq);
    while (cur != SIR_NONE) {
        const SirTerm *t;
        int32_t ri;
        SirBlock next = SIR_NONE;

        if (cur == fall)
            break;
        if (stop && cur < sc->nb && bs_get(stop, cur)) {
            *ok = false;
            break;
        }
        if (loop && cur == loop->cont) {
            SNode *n = node_new(sc, SN_CONTINUE);

            n->pos = (Pos){0, 0};
            seq_push(sc, &seq, n);
            break;
        }
        if (loop && cur == loop->exit) {
            SNode *n = node_new(sc, SN_BREAK);

            n->pos = (Pos){0, 0};
            seq_push(sc, &seq, n);
            break;
        }
        if (cur >= sc->nb || sc->consumed[cur]) {
            *ok = false;
            break;
        }
        if (!sc->reach[cur])
            break;
        ri = sc->reg_of[cur];
        if (ri >= 0) {
            const SirRegion *reg = &sc->b->regions[ri];
            SNode *n;

            if (reg->kind == SREG_IF)
                n = build_if_region(sc, cur, reg, stop, loop, ok, &next);
            else if (reg->kind == SREG_LOOP)
                n = build_loop_region(sc, cur, reg, stop, loop, ok, &next);
            else {
                *ok = false;
                break;
            }
            if (!*ok || !n)
                break;
            seq_push(sc, &seq, n);
            cur = next;
            continue;
        }
        sc->consumed[cur] = 1;
        if (block_has_emitted(sc, cur)) {
            SNode *st = node_new(sc, SN_STMTS);

            st->blk = cur;
            seq_push(sc, &seq, st);
        }
        {
            SNode *g = node_new(sc, SN_GUARDS);

            g->blk = cur;
            seq_push(sc, &seq, g);
        }
        t = lv_block_term(sc->b, cur);
        if (!t) {
            *ok = false;
            break;
        }
        switch (lv_term_kind(t)) {
        case TM_RETURN:
        case TM_TRAP: {
            SNode *n = node_new(sc, SN_TERM);

            n->blk = cur;
            seq_push(sc, &seq, n);
            break;
        }
        case TM_CALL: {
            SNode *n = node_new(sc, SN_CALL);
            SirBlock target = lv_term_call_target(t);

            n->blk = cur;
            seq_push(sc, &seq, n);
            append_transition(sc, &seq, cur, target, stop, fall, loop, ok, &next);
            cur = *ok ? next : SIR_NONE;
            continue;
        }
        case TM_GOTO: {
            SirBlock target;

            if (is_explicit_goto(t)) {
                *ok = false;
                break;
            }
            target = lv_term_goto_target(t);
            append_transition(sc, &seq, cur, target, stop, fall, loop, ok, &next);
            cur = *ok ? next : SIR_NONE;
            continue;
        }
        case TM_SWITCH:
            *ok = false;
            break;
        default:
            *ok = false;
            break;
        }
        break;
    }
    return seq.head;
}

/* ---- render inlined expressions, conditions and loop increments ---- */

static const char *render_inline_rv(StructCtx *sc, const SirRvalue *rv,
                                    bool cond_ctx) {
    Emit *e = sc->e;
    uint8_t k = lv_rvalue_kind(rv);

    if (k == RV_USE) {
        return emit_operand_text(e, lv_rvalue_op(rv, 0));
    }
    if (k == RV_BINARY) {
        const SirOperand *o0 = lv_rvalue_op(rv, 0);
        const SirOperand *o1 = lv_rvalue_op(rv, 1);
        const Type *rt = em_ty(e, lv_rvalue_ty(rv));
        const Type *t0 = em_ty(e, (const Type *)lv_operand_ty(o0));
        const Type *t1 = em_ty(e, (const Type *)lv_operand_ty(o1));
        const char *l = emit_operand_text(e, o0);
        const char *r = emit_operand_text(e, o1);

        return emit_binop_expr(e, rt, t0, t1, lv_rvalue_sub(rv), l, r, o0, o1, cond_ctx);
    }
    if (k == RV_UNARY) {
        const SirOperand *o0 = lv_rvalue_op(rv, 0);
        const Type *rt = em_ty(e, lv_rvalue_ty(rv));
        const Type *t0 = em_ty(e, (const Type *)lv_operand_ty(o0));
        const char *x = emit_operand_text(e, o0);

        return emit_unop_expr(e, rt, t0, lv_rvalue_sub(rv), x, cond_ctx);
    }
    return NULL;
}

static const char *render_cond(StructCtx *sc, const Cond *c) {
    Emit *e = sc->e;

    if (!c)
        return "false";
    switch ((CondKind)c->kind) {
    case CK_TRUE:
        cw_include(e->cw, "stdbool.h", true);
        return "true";
    case CK_FALSE:
        cw_include(e->cw, "stdbool.h", true);
        return "false";
    case CK_TEST: {
        const SirTerm *t = lv_block_term(sc->b, c->blk);
        const SirOperand *d = t ? lv_term_switch_discr(t) : NULL;
        const SirOrigin *save = e->org;
        const char *ex;

        e->org = lv_term_origin(t);
        if (!d) {
            e->org = save;
            return "true";
        }
        ex = emit_operand_text(e, d);
        e->org = save;
        if (!ex)
            return "false";
        return ex;
    }
    case CK_NOT: {
        const char *a = render_cond(sc, c->a);

        return em_fmt(e, "(!%s)", a);
    }
    case CK_AND: {
        const char *a = render_cond(sc, c->a);
        const char *b = render_cond(sc, c->b);

        return em_fmt(e, "(%s && %s)", a, b);
    }
    case CK_OR: {
        const char *a = render_cond(sc, c->a);
        const char *b = render_cond(sc, c->b);

        return em_fmt(e, "(%s || %s)", a, b);
    }
    case CK_TERN: {
        const char *a = render_cond(sc, c->a);
        const char *b = render_cond(sc, c->b);
        const char *d = render_cond(sc, c->c);

        return em_fmt(e, "(%s ? %s : %s)", a, b, d);
    }
    }
    return "false";
}

static bool render_tree(StructCtx *sc, SNode *n) {
    Emit *e = sc->e;

    for (; n; n = n->next) {
        if (n->kind == SN_IF || n->kind == SN_LOOP) {
            n->cond_text = render_cond(sc, n->cond);
            if (!n->cond_text)
                return false;
        }
        if (n->kind == SN_LOOP && n->has_inc) {
            const char *vname = emit_local_cname(e, n->inc_local);
            const Type *vt = local_ty(sc, n->inc_local);

            if (!vname || !vt)
                return false;
            if (!em_is_int(vt)) {
                n->inc_text = em_fmt(e, "%s++", vname);
            } else {
                IntKind ik = em_int_kind(vt);
                const CInt *ci = cint_get(cw_model(e->cw), ik);
                const char *one = cint_lit(e->cw, ik, 1, false);

                if (ci && !ci->is_signed) {
                    n->inc_text = em_fmt(e, "%s++", vname);
                } else {
                    const char *ex = emit_binop_expr(e, vt, vt, vt, BIN_ADD,
                                                     vname, one, NULL, NULL, false);

                    if (!ex)
                        return false;
                    n->inc_text = em_fmt(e, "%s = %s", vname, ex);
                }
            }
        }
        if (n->kind == SN_IF) {
            if (!render_tree(sc, n->thenb) || !render_tree(sc, n->elseb))
                return false;
        } else if (n->kind == SN_LOOP) {
            if (!render_tree(sc, n->thenb))
                return false;
        }
    }
    return true;
}

static bool render_inlines(StructCtx *sc) {
    Emit *e = sc->e;
    uint32_t i;

    for (i = 0; i < sc->ninl; i++) {
        uint32_t id = sc->inl_order[i];
        InlineRec *rec = &sc->inl[id];
        const SirStmt *st;
        const SirOrigin *save = e->org;
        const char *ex;

        if (!rec->present || rec->blk >= sc->nb)
            return false;
        st = lv_block_stmt(sc->b, rec->blk, rec->si);
        e->org = st ? lv_stmt_origin(st) : NULL;
        ex = render_inline_rv(sc, rec->rv, rec->cond_ctx);
        e->org = save;
        if (!ex)
            return false;
        sc->inl_expr[id] = ex;
    }
    return true;
}

/* ---- emission ---- */

static bool emit_statements(StructCtx *sc, SirBlock blk) {
    Emit *e = sc->e;
    uint32_t i, n = lv_block_nstmt(sc->b, blk);

    for (i = 0; i < n; i++) {
        const SirStmt *st = lv_block_stmt(sc->b, blk, i);

        if (!st || stmt_is_storage(st) || stmt_skipped(sc, blk, i))
            continue;
        e->org = lv_stmt_origin(st);
        if (!emit_sir_stmt(e, st))
            return false;
    }
    return true;
}

static bool emit_tree(StructCtx *sc, SNode *n) {
    Emit *e = sc->e;

    for (; n; n = n->next) {
        switch ((SNodeKind)n->kind) {
        case SN_STMTS:
            if (!emit_statements(sc, n->blk))
                return false;
            break;
        case SN_GUARDS:
            emit_bounds_guards(e, n->blk);
            break;
        case SN_CALL: {
            const SirTerm *t = lv_block_term(sc->b, n->blk);

            if (!t || lv_term_kind(t) != TM_CALL)
                return false;
            e->org = lv_term_origin(t);
            if (!emit_term_call_nogoto(e, t))
                return false;
            break;
        }
        case SN_TERM: {
            const SirTerm *t = lv_block_term(sc->b, n->blk);

            if (!t)
                return false;
            e->org = lv_term_origin(t);
            if (!emit_sir_term(e, t))
                return false;
            break;
        }
        case SN_BREAK:
        case SN_CONTINUE:
            cw_line(e->cw, CW_FUNCS, n->pos);
            em_printf(e, "%s;", n->kind == SN_BREAK ? "break" : "continue");
            break;
        case SN_IF:
            cw_line(e->cw, CW_FUNCS, n->pos);
            em_printf(e, "if (%s)", n->cond_text ? n->cond_text : "false");
            em_printf(e, "{");
            e->indent++;
            if (!emit_tree(sc, n->thenb))
                return false;
            e->indent--;
            if (n->elseb) {
                em_printf(e, "}");
                em_printf(e, "else");
                em_printf(e, "{");
                e->indent++;
                if (!emit_tree(sc, n->elseb))
                    return false;
                e->indent--;
                em_printf(e, "}");
            } else {
                em_printf(e, "}");
            }
            break;
        case SN_LOOP:
            cw_line(e->cw, CW_FUNCS, n->pos);
            if (n->has_inc)
                em_printf(e, "for (; %s; %s)",
                          n->cond_text ? n->cond_text : "false",
                          n->inc_text ? n->inc_text : "");
            else
                em_printf(e, "while (%s)",
                          n->cond_text ? n->cond_text : "false");
            em_printf(e, "{");
            e->indent++;
            if (!emit_tree(sc, n->thenb))
                return false;
            e->indent--;
            em_printf(e, "}");
            break;
        default:
            return false;
        }
    }
    return true;
}

/* ---- entry points ---- */

static bool prepare_fail(Emit *e, StructCtx *sc) {
    if (sc && sc->a) {
        arena_free(sc->a);
        sc->a = NULL;
    }
    e->stree = NULL;
    e->local_skip = NULL;
    e->nlocal_skip = 0;
    e->inl_expr = NULL;
    e->ninl_expr = 0;
    return false;
}

static bool region_has_defer_or_drop(StructCtx *sc) {
    uint32_t blk, si;

    for (blk = 0; blk < sc->nb; blk++) {
        const SirTerm *t = lv_block_term(sc->b, blk);
        uint32_t n = lv_block_nstmt(sc->b, blk);

        if (!sc->reach[blk])
            continue;
        if (t && lv_origin_defer(lv_term_origin(t)) != SIR_NONE)
            return true;
        for (si = 0; si < n; si++) {
            const SirStmt *st = lv_block_stmt(sc->b, blk, si);
            uint8_t k;

            if (!st)
                continue;
            if (lv_origin_defer(lv_stmt_origin(st)) != SIR_NONE)
                return true;
            k = lv_stmt_kind(st);
            if (k == ST_DROP || k == ST_FREE || k == ST_DEFER_ARM)
                return true;
        }
    }
    return false;
}

bool emit_struct_prepare(Emit *e, const SirBody *b) {
    StructCtx sc;
    Arena *a;
    uint64_t *stop;
    bool ok = true;
    uint32_t i;

    emit_struct_clear(e);
    if (!e || !b || lv_body_nblocks(b) == 0)
        return false;
    a = arena_new();
    if (!a)
        return false;
    memset(&sc, 0, sizeof sc);
    sc.e = e;
    sc.b = b;
    sc.a = a;
    sc.nb = lv_body_nblocks(b);
    sc.nlocals = lv_body_nlocals(b);
    sc.nargs = lv_body_nargs(b);
    sc.words = (sc.nb + 1 + 63u) / 64u;
    sc.cn_true = cond_new(&sc, CK_TRUE, SIR_NONE, NULL, NULL, NULL);
    sc.cn_false = cond_new(&sc, CK_FALSE, SIR_NONE, NULL, NULL, NULL);
    sc.consumed = arena_alloc(a, sc.nb ? sc.nb : 1);
    memset(sc.consumed, 0, sc.nb ? sc.nb : 1);
    sc.sskip = arena_alloc(a, (size_t)sc.nb * sizeof *sc.sskip);
    memset(sc.sskip, 0, (size_t)sc.nb * sizeof *sc.sskip);
    for (i = 0; i < sc.nb; i++) {
        uint32_t n = lv_block_nstmt(b, i);

        sc.sskip[i] = arena_alloc(a, n ? n : 1);
        memset(sc.sskip[i], 0, n ? n : 1);
    }
    sc.local_mode = arena_alloc(a, sc.nlocals ? sc.nlocals : 1);
    memset(sc.local_mode, 0, sc.nlocals ? sc.nlocals : 1);
    if (!build_adj(&sc))
        return prepare_fail(e, &sc);
    compute_reach(&sc);
    {
        SirBlock entry = lv_body_entry(b);

        if (entry == SIR_NONE || entry >= sc.nb || sc.reach[entry] == 0)
            return prepare_fail(e, &sc);
    }
    compute_dom(&sc);
    build_region_map(&sc);
    if (region_has_defer_or_drop(&sc))
        return prepare_fail(e, &sc);
    count_all(&sc);
    decide_inlining(&sc);
    stop = bs_alloc(&sc);
    bs_zero(stop, sc.words);
    sc.root = build_region(&sc, lv_body_entry(b), stop, SIR_NONE, NULL, &ok);
    if (!ok || !sc.root || sc.failed)
        return prepare_fail(e, &sc);
    for (i = 0; i < sc.nb; i++) {
        if (sc.reach[i] && !sc.consumed[i])
            return prepare_fail(e, &sc);
    }
    /* Render inlined expressions and conditions with the function's naming
       context active; the hook sees earlier inlines through e->inl_expr. */
    e->inl_expr = sc.inl_expr;
    e->ninl_expr = sc.nlocals;
    if (!render_inlines(&sc) || !render_tree(&sc, sc.root)) {
        e->inl_expr = NULL;
        e->ninl_expr = 0;
        return prepare_fail(e, &sc);
    }
    /* Locals assigned unconditionally in the entry block do not need the
       {0} initializer. */
    {
        SirBlock entry = lv_body_entry(b);

        if (entry != SIR_NONE && entry < sc.nb) {
            uint32_t n = lv_block_nstmt(b, entry);

            for (i = 0; i < n; i++) {
                const SirStmt *st = lv_block_stmt(b, entry, i);
                const SirPlace *dst;
                uint32_t id = SIR_NONE;
                const Type *t;

                if (!st || lv_stmt_kind(st) != ST_ASSIGN ||
                    stmt_skipped(&sc, entry, i))
                    continue;
                dst = lv_stmt_assign_dst(st);
                if (!simple_local_place(dst, &id) || id >= sc.nlocals)
                    continue;
                if (id >= 1 && id <= sc.nargs)
                    continue;
                if (sc.local_mode[id] != 0)
                    continue;
                if (!emit_fn_local_used(e, id))
                    continue;
                t = local_ty(&sc, id);
                if (!t)
                    continue;
                t = ty_prune(t);
                if (!t)
                    continue;
                if (!(t->kind == TY_PRIM || t->kind == TY_PTR ||
                      t->kind == TY_REF || t->kind == TY_MUT))
                    continue;
                if (t->kind == TY_PRIM && t->prim == P_VOID)
                    continue;
                sc.local_mode[id] = 2;
            }
        }
    }
    {
        StructCtx *persist = arena_alloc(a, sizeof *persist);

        *persist = sc;
        persist->e = e;
        e->stree = persist;
    }
    e->local_skip = sc.local_mode;
    e->nlocal_skip = sc.nlocals;
    return true;
}

bool emit_struct_emit(Emit *e) {
    StructCtx *sc;

    if (!e || !e->stree)
        return false;
    sc = (StructCtx *)e->stree;
    sc->e = e;
    return emit_tree(sc, sc->root);
}
