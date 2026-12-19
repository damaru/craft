#include "eval.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Val *val_unit(Arena *a) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = V_UNIT;
    return v;
}

Val *val_int(Arena *a, uint64_t x, unsigned bits, bool sgn) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = V_INT;
    v->i = io_wrap(x, bits, sgn);
    v->bits = bits;
    v->sgn = sgn;
    return v;
}

Val *val_bool(Arena *a, bool b) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = V_BOOL;
    v->i = b ? 1 : 0;
    return v;
}

Val *val_char(Arena *a, uint32_t ch) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = V_CHAR;
    v->i = ch;
    return v;
}

Val *val_str(Arena *a, const uint8_t *bytes, uint32_t len) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    uint8_t *copy = (uint8_t *)arena_alloc(a, len + 1);
    memset(v, 0, sizeof *v);
    if (len && bytes)
        memcpy(copy, bytes, len);
    copy[len] = 0;
    v->k = V_STR;
    v->bytes = copy;
    v->n = len;
    return v;
}

Val *val_agg(Arena *a, VKind k, Val **el, uint32_t n) {
    Val *v = (Val *)arena_alloc(a, sizeof *v);
    memset(v, 0, sizeof *v);
    v->k = k;
    v->n = n;
    if (n) {
        v->el = (Val **)arena_alloc(a, n * sizeof *v->el);
        memcpy(v->el, el, n * sizeof *v->el);
    }
    return v;
}

Val *val_variant(Arena *a, uint64_t disc, Val **el, uint32_t n) {
    Val *v = val_agg(a, V_VARIANT, el, n);
    v->tag = disc;
    return v;
}

Val *val_clone(Arena *a, const Val *v) {
    uint32_t i;
    Val *nv;

    if (!v)
        return val_unit(a);
    nv = (Val *)arena_alloc(a, sizeof *nv);
    *nv = *v;
    if (v->el && v->n > 0) {
        nv->el = (Val **)arena_alloc(a, v->n * sizeof *nv->el);
        for (i = 0; i < v->n; i++)
            nv->el[i] = val_clone(a, v->el[i]);
    }
    return nv;
}

bool val_equal(const Val *a, const Val *b) {
    uint32_t i;

    if (a == b)
        return true;
    if (!a || !b || a->k != b->k)
        return false;
    switch (a->k) {
    case V_UNIT:    return true;
    case V_INT:     return a->bits == b->bits && a->sgn == b->sgn && a->i == b->i;
    case V_BOOL:    return (a->i != 0) == (b->i != 0);
    case V_CHAR:    return a->i == b->i;
    case V_STR:     return a->n == b->n && (a->n == 0 || memcmp(a->bytes, b->bytes, a->n) == 0);
    case V_VARIANT:
        if (a->tag != b->tag || a->n != b->n)
            return false;
        for (i = 0; i < a->n; i++)
            if (!val_equal(a->el[i], b->el[i]))
                return false;
        return true;
    case V_AGG:
    case V_SLICE:
        if (a->n != b->n)
            return false;
        for (i = 0; i < a->n; i++)
            if (!val_equal(a->el[i], b->el[i]))
                return false;
        return true;
    default:
        return false;
    }
}

size_t val_text(char *buf, size_t cap, const Val *v) {
    int n = 0;

    if (!buf || cap == 0)
        return 0;
    if (!v) {
        n = snprintf(buf, cap, "()");
        return n > 0 ? (size_t)n : 0;
    }
    switch (v->k) {
    case V_UNIT: n = snprintf(buf, cap, "()"); break;
    case V_BOOL: n = snprintf(buf, cap, "%s", v->i ? "true" : "false"); break;
    case V_CHAR: n = snprintf(buf, cap, "'\\x%02x'", (unsigned)v->i); break;
    case V_INT:
        if (v->sgn)
            n = snprintf(buf, cap, "%lld", (long long)io_sext(v->i, v->bits));
        else
            n = snprintf(buf, cap, "%llu", (unsigned long long)v->i);
        break;
    case V_STR:
        n = snprintf(buf, cap, "\"%.*s\"", (int)v->n, v->bytes ? (const char *)v->bytes : "");
        break;
    case V_VARIANT:
        n = snprintf(buf, cap, "variant#%llu", (unsigned long long)v->tag);
        break;
    case V_AGG:
    case V_SLICE:
        n = snprintf(buf, cap, "[len=%u]", v->n);
        break;
    }
    return n > 0 ? (size_t)n : 0;
}

/* ---- Evaluator environment ---- */

typedef struct EnvSlot {
    VarId id;
    Val *val;
} EnvSlot;

typedef enum FlowKind {
    FL_NONE = 0,
    FL_RETURN,
    FL_BREAK,
    FL_CONTINUE,
    FL_TRAP
} FlowKind;

typedef struct EvalState {
    ProofCx *pcx;
    const CFn *const *fns;
    size_t nfns;
    Sym cur_fn;
    EnvSlot *slots;
    uint32_t nslots;
    uint32_t cap_slots;
    FlowKind flow;
    Val *ret_val;
    IoTrap trap;
    const char *trap_msg;
    Pos trap_at;
    uint32_t depth;
} EvalState;

static Val **env_find(EvalState *st, VarId id) {
    uint32_t i;

    for (i = st->nslots; i > 0; i--) {
        if (st->slots[i - 1].id == id)
            return &st->slots[i - 1].val;
    }
    return NULL;
}

static void env_push(EvalState *st, VarId id, Val *v) {
    if (st->nslots == st->cap_slots) {
        size_t ncap = base_cap_grow(st->cap_slots, st->nslots + 1, sizeof *st->slots, "eval env");
        st->slots = (EnvSlot *)base_realloc_n(st->slots, ncap, sizeof *st->slots, "eval env");
        st->cap_slots = (uint32_t)ncap;
    }
    st->slots[st->nslots].id = id;
    st->slots[st->nslots].val = v;
    st->nslots++;
}

static void set_trap(EvalState *st, IoTrap t, const char *msg, Pos at) {
    st->flow = FL_TRAP;
    st->trap = t;
    st->trap_msg = msg ? msg : io_trap_text(t);
    st->trap_at = at;
}

static const CFn *find_fn(const EvalState *st, Sym name) {
    size_t i;

    for (i = 0; i < st->nfns; i++)
        if (st->fns[i] && st->fns[i]->name == name)
            return st->fns[i];
    return proof_cx_find_fn(st->pcx, name);
}

static Val *eval_node(EvalState *st, CId id);

static bool match_pat(EvalState *st, CId pat_id, Val *v) {
    const CNode *p = core_get(st->pcx->core, pat_id);
    uint32_t i;

    if (!p)
        return false;
    switch (p->k) {
    case CK_PAT_WILD:
        return true;
    case CK_PAT_VAR:
        env_push(st, (VarId)p->lit, v);
        return true;
    case CK_PAT_LIT: {
        Val *lv = eval_node(st, p->n ? p->kid[0] : 0);
        return st->flow == FL_NONE && val_equal(v, lv);
    }
    case CK_PAT_VARIANT:
        if (!v || v->k != V_VARIANT || v->tag != p->lit || v->n != p->n)
            return false;
        for (i = 0; i < p->n; i++)
            if (!match_pat(st, p->kid[i], v->el[i]))
                return false;
        return true;
    case CK_PAT_TUPLE:
        if (!v || v->k != V_AGG || v->n != p->n)
            return false;
        for (i = 0; i < p->n; i++)
            if (!match_pat(st, p->kid[i], v->el[i]))
                return false;
        return true;
    default:
        return false;
    }
}

static Val *eval_call_inner(EvalState *st, const CFn *f, Val **args, Pos at) {
    uint32_t saved_slots = st->nslots;
    Sym saved_fn = st->cur_fn;
    uint32_t i;
    Val *res;

    if (!f) {
        set_trap(st, IO_TRAP_CAST, "unknown function", at);
        return val_unit(st->pcx->ar);
    }
    if (st->depth > 512) {
        set_trap(st, IO_TRAP_OVERFLOW, "recursion depth limit exceeded", at);
        return val_unit(st->pcx->ar);
    }
    st->depth++;
    st->cur_fn = f->name;
    for (i = 0; i < f->np; i++)
        env_push(st, f->params[i], val_clone(st->pcx->ar, args[i]));

    res = eval_node(st, f->body);
    if (st->flow == FL_RETURN) {
        res = st->ret_val ? st->ret_val : val_unit(st->pcx->ar);
        st->flow = FL_NONE;
        st->ret_val = NULL;
    }
    /* Copy-out for PM_MUT parameters. */
    if (st->flow == FL_NONE && f->pmode) {
        for (i = 0; i < f->np; i++) {
            if (f->pmode[i] == PM_MUT)
                args[i] = st->slots[saved_slots + i].val;
        }
    }
    st->nslots = saved_slots;
    st->cur_fn = saved_fn;
    st->depth--;
    return res;
}

static Val *eval_node(EvalState *st, CId id) {
    Core *c = st->pcx->core;
    Arena *ar = st->pcx->ar;
    const CNode *nd = core_get(c, id);
    uint32_t i;

    if (!nd || st->flow != FL_NONE)
        return val_unit(ar);
    if (!proof_fuel_step(st->pcx, st->cur_fn, nd->at)) {
        set_trap(st, IO_TRAP_OVERFLOW, "fuel exhausted", nd->at);
        return val_unit(ar);
    }

    switch (nd->k) {
    case CK_LIT_INT: {
        unsigned bits = 32;
        bool sgn = true;
        (void)core_ty_is_int(c, nd->ty, &bits, &sgn);
        return val_int(ar, nd->lit, bits, sgn);
    }
    case CK_LIT_BOOL:
        return val_bool(ar, nd->lit != 0);
    case CK_LIT_CHAR:
        return val_char(ar, (uint32_t)nd->lit);
    case CK_LIT_STR: {
        size_t len = 0;
        const uint8_t *b = core_str_bytes(c, id, &len);
        return val_str(ar, b, (uint32_t)len);
    }
    case CK_VAR: {
        Val **slot = env_find(st, (VarId)nd->lit);
        return slot ? *slot : val_unit(ar);
    }
    case CK_PRIM: {
        /* Short-circuit logical operators */
        if (nd->op == OP_LAND && nd->n == 2) {
            Val *a = eval_node(st, nd->kid[0]);
            if (st->flow != FL_NONE) return val_unit(ar);
            if (!a->i) return val_bool(ar, false);
            Val *b = eval_node(st, nd->kid[1]);
            return val_bool(ar, b->i != 0);
        }
        if (nd->op == OP_LOR && nd->n == 2) {
            Val *a = eval_node(st, nd->kid[0]);
            if (st->flow != FL_NONE) return val_unit(ar);
            if (a->i) return val_bool(ar, true);
            Val *b = eval_node(st, nd->kid[1]);
            return val_bool(ar, b->i != 0);
        }
        if (nd->n == 1) {
            Val *a = eval_node(st, nd->kid[0]);
            uint64_t out = 0;
            IoTrap tr;
            if (st->flow != FL_NONE) return val_unit(ar);
            if (nd->op == OP_NOT)
                return val_bool(ar, a->i == 0);
            tr = io_un(nd->op, a->bits ? a->bits : 32, a->sgn, a->i, &out);
            if (tr != IO_OK) { set_trap(st, tr, NULL, nd->at); return val_unit(ar); }
            return val_int(ar, out, a->bits ? a->bits : 32, a->sgn);
        }
        if (nd->n == 2) {
            Val *a = eval_node(st, nd->kid[0]);
            Val *b;
            uint64_t out = 0;
            IoTrap tr;
            if (st->flow != FL_NONE) return val_unit(ar);
            b = eval_node(st, nd->kid[1]);
            if (st->flow != FL_NONE) return val_unit(ar);
            if (nd->op == OP_EQ && a->k != V_INT)
                return val_bool(ar, val_equal(a, b));
            if (nd->op == OP_NE && a->k != V_INT)
                return val_bool(ar, !val_equal(a, b));
            tr = io_bin(nd->op, a->bits ? a->bits : 32, a->sgn, a->i, b->i, &out);
            if (tr != IO_OK) { set_trap(st, tr, NULL, nd->at); return val_unit(ar); }
            if (nd->op >= OP_EQ && nd->op <= OP_GE)
                return val_bool(ar, out != 0);
            return val_int(ar, out, a->bits ? a->bits : 32, a->sgn);
        }
        return val_unit(ar);
    }
    case CK_CAST: {
        Val *a = eval_node(st, nd->n ? nd->kid[0] : 0);
        unsigned to_bits = 32;
        bool to_sgn = true;
        uint64_t out = 0;
        if (st->flow != FL_NONE) return val_unit(ar);
        if (core_ty_is_int(c, nd->ty, &to_bits, &to_sgn)) {
            uint64_t src = (a->k == V_VARIANT) ? a->tag : a->i;
            unsigned fb = (a->k == V_INT && a->bits) ? a->bits : 32;
            bool fs = (a->k == V_INT) ? a->sgn : false;
            io_cast(fb, fs, to_bits, to_sgn, src, &out);
            return val_int(ar, out, to_bits, to_sgn);
        }
        return a;
    }
    case CK_CALL: {
        uint32_t nt = (uint32_t)nd->lit;
        uint32_t na = nd->n > nt ? nd->n - nt : 0;
        Val **args = na ? (Val **)xmalloc(na * sizeof *args) : NULL;
        const CFn *callee = find_fn(st, nd->name);
        Val *res;
        for (i = 0; i < na; i++) {
            args[i] = eval_node(st, nd->kid[nt + i]);
            if (st->flow != FL_NONE) { free(args); return val_unit(ar); }
        }
        res = eval_call_inner(st, callee, args, nd->at);
        /* Propagate PM_MUT copy-out back to caller's CK_VAR argument slots. */
        if (st->flow == FL_NONE && callee && callee->pmode) {
            for (i = 0; i < na && i < callee->np; i++) {
                if (callee->pmode[i] == PM_MUT) {
                    const CNode *an = core_get(c, nd->kid[nt + i]);
                    if (an && an->k == CK_VAR) {
                        Val **slot = env_find(st, (VarId)an->lit);
                        if (slot) *slot = args[i];
                    }
                }
            }
        }
        free(args);
        return res;
    }
    case CK_IF: {
        Val *cond = eval_node(st, nd->n > 0 ? nd->kid[0] : 0);
        if (st->flow != FL_NONE) return val_unit(ar);
        if (cond->i)
            return eval_node(st, nd->n > 1 ? nd->kid[1] : 0);
        if (nd->n > 2 && nd->kid[2])
            return eval_node(st, nd->kid[2]);
        return val_unit(ar);
    }
    case CK_MATCH: {
        Val *scr = eval_node(st, nd->n > 0 ? nd->kid[0] : 0);
        if (st->flow != FL_NONE) return val_unit(ar);
        for (i = 1; i < nd->n; i++) {
            const CNode *arm = core_get(c, nd->kid[i]);
            uint32_t saved = st->nslots;
            if (arm && arm->k == CK_ARM && arm->n >= 2 && match_pat(st, arm->kid[0], scr)) {
                Val *r = eval_node(st, arm->kid[1]);
                st->nslots = saved;
                return r;
            }
            st->nslots = saved;
        }
        set_trap(st, IO_TRAP_CAST, "non-exhaustive match", nd->at);
        return val_unit(ar);
    }
    case CK_TUPLE:
    case CK_STRUCT:
    case CK_ARRAY: {
        Val **el = nd->n ? (Val **)xmalloc(nd->n * sizeof *el) : NULL;
        Val *res;
        for (i = 0; i < nd->n; i++) {
            el[i] = eval_node(st, nd->kid[i]);
            if (st->flow != FL_NONE) { free(el); return val_unit(ar); }
        }
        res = val_agg(ar, V_AGG, el, nd->n);
        free(el);
        return res;
    }
    case CK_VARIANT: {
        Val **el = nd->n ? (Val **)xmalloc(nd->n * sizeof *el) : NULL;
        Val *res;
        for (i = 0; i < nd->n; i++) {
            el[i] = eval_node(st, nd->kid[i]);
            if (st->flow != FL_NONE) { free(el); return val_unit(ar); }
        }
        res = val_variant(ar, nd->lit, el, nd->n);
        free(el);
        return res;
    }
    case CK_FIELD: {
        Val *base = eval_node(st, nd->n ? nd->kid[0] : 0);
        if (st->flow != FL_NONE) return val_unit(ar);
        if ((base->k == V_AGG || base->k == V_SLICE) && nd->lit < base->n)
            return base->el[nd->lit];
        return val_unit(ar);
    }
    case CK_INDEX: {
        Val *base = eval_node(st, nd->n > 0 ? nd->kid[0] : 0);
        Val *idx;
        if (st->flow != FL_NONE) return val_unit(ar);
        idx = eval_node(st, nd->n > 1 ? nd->kid[1] : 0);
        if (st->flow != FL_NONE) return val_unit(ar);
        if (base->k == V_STR) {
            if (idx->i >= base->n) { set_trap(st, IO_TRAP_OVERFLOW, "index out of bounds", nd->at); return val_unit(ar); }
            return val_int(ar, base->bytes[idx->i], 8, false);
        }
        if ((base->k == V_AGG || base->k == V_SLICE)) {
            if (idx->i >= base->n) { set_trap(st, IO_TRAP_OVERFLOW, "index out of bounds", nd->at); return val_unit(ar); }
            return base->el[idx->i];
        }
        return val_unit(ar);
    }
    case CK_LEN: {
        Val *base = eval_node(st, nd->n ? nd->kid[0] : 0);
        if (st->flow != FL_NONE) return val_unit(ar);
        return val_int(ar, base->n, st->pcx->tgt.usize_bits, false);
    }
    case CK_BLOCK: {
        uint32_t saved = st->nslots;
        Val *last = val_unit(ar);
        for (i = 0; i < nd->n && st->flow == FL_NONE; i++)
            last = eval_node(st, nd->kid[i]);
        st->nslots = saved;
        return last;
    }
    case CK_VARDECL: {
        Val *init = (nd->n && nd->kid[0]) ? eval_node(st, nd->kid[0]) : val_unit(ar);
        if (st->flow == FL_NONE)
            env_push(st, (VarId)nd->lit, init);
        return val_unit(ar);
    }
    case CK_ASSIGN: {
        const CNode *lhs = nd->n > 0 ? core_get(c, nd->kid[0]) : NULL;
        Val *rhs = eval_node(st, nd->n > 1 ? nd->kid[1] : 0);
        if (st->flow != FL_NONE || !lhs) return val_unit(ar);
        if (lhs->k == CK_VAR) {
            Val **slot = env_find(st, (VarId)lhs->lit);
            if (slot) *slot = rhs;
        } else if (lhs->k == CK_INDEX && lhs->n >= 2) {
            Val *base = eval_node(st, lhs->kid[0]);
            Val *idx = eval_node(st, lhs->kid[1]);
            if (st->flow == FL_NONE && (base->k == V_AGG || base->k == V_SLICE)) {
                if (idx->i >= base->n)
                    set_trap(st, IO_TRAP_OVERFLOW, "index out of bounds", nd->at);
                else
                    base->el[idx->i] = rhs;
            }
        }
        return val_unit(ar);
    }
    case CK_WHILE: {
        for (;;) {
            Val *cond = eval_node(st, nd->n > 0 ? nd->kid[0] : 0);
            if (st->flow != FL_NONE || !cond->i)
                break;
            (void)eval_node(st, nd->n > 2 ? nd->kid[2] : 0);
            if (st->flow == FL_BREAK) { st->flow = FL_NONE; break; }
            if (st->flow == FL_CONTINUE) { st->flow = FL_NONE; continue; }
            if (st->flow != FL_NONE) break;
        }
        return val_unit(ar);
    }
    case CK_BREAK:    st->flow = FL_BREAK; return val_unit(ar);
    case CK_CONTINUE: st->flow = FL_CONTINUE; return val_unit(ar);
    case CK_RETURN: {
        Val *rv = (nd->n && nd->kid[0]) ? eval_node(st, nd->kid[0]) : val_unit(ar);
        if (st->flow == FL_NONE) {
            st->ret_val = rv;
            st->flow = FL_RETURN;
        }
        return rv;
    }
    case CK_HOLDS: {
        Val *b = eval_node(st, nd->n ? nd->kid[0] : 0);
        return val_bool(ar, b->i != 0);
    }
    case CK_EQ: {
        Val *lhs = eval_node(st, nd->n > 1 ? nd->kid[1] : 0);
        Val *rhs;
        if (st->flow != FL_NONE) return val_bool(ar, false);
        rhs = eval_node(st, nd->n > 2 ? nd->kid[2] : 0);
        if (st->flow != FL_NONE) return val_bool(ar, false);
        return val_bool(ar, val_equal(lhs, rhs));
    }
    case CK_IMPL: {
        Val *lhs = eval_node(st, nd->n > 0 ? nd->kid[0] : 0);
        if (st->flow != FL_NONE) return val_bool(ar, false);
        if (!lhs->i) return val_bool(ar, true);
        return eval_node(st, nd->n > 1 ? nd->kid[1] : 0);
    }
    default:
        return val_unit(ar);
    }
}

EvalOut eval_call(ProofCx *pcx, const CFn *f, Val **args,
                  const CFn *const *fns, size_t nfns) {
    EvalState st;
    EvalOut out;

    memset(&st, 0, sizeof st);
    memset(&out, 0, sizeof out);
    st.pcx = pcx;
    st.fns = fns;
    st.nfns = nfns;
    out.v = eval_call_inner(&st, f, args, (Pos){ 0, 0 });
    out.ok = (st.flow == FL_NONE);
    out.trap = st.trap;
    out.msg = st.trap_msg;
    out.at = st.trap_at;
    out.fn = st.cur_fn;
    free(st.slots);
    return out;
}

EvalOut eval_prop(ProofCx *pcx, CId prop, const VarId *params, Val **args, uint32_t np,
                  const CFn *const *fns, size_t nfns) {
    EvalState st;
    EvalOut out;
    uint32_t i;

    memset(&st, 0, sizeof st);
    memset(&out, 0, sizeof out);
    st.pcx = pcx;
    st.fns = fns;
    st.nfns = nfns;
    for (i = 0; i < np; i++)
        env_push(&st, params[i], args[i]);
    out.v = eval_node(&st, prop);
    out.ok = (st.flow == FL_NONE);
    out.trap = st.trap;
    out.msg = st.trap_msg;
    out.at = st.trap_at;
    out.fn = st.cur_fn;
    free(st.slots);
    return out;
}
