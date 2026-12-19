#include "caps.h"

#include <stdlib.h>
#include <string.h>

#include "map.h"

/* Iterative Tarjan SCC closure over per-unit function summaries plus
 * imported @fnsum records (spec/bindings.md §1.4). */

typedef struct CloseEntry {
    const char *name;
    CapSet closed;
} CloseEntry;

struct CapClose {
    CloseEntry *entries;
    uint32_t n;
    Map *by_name; /* owned by Arena? No, map_new_str is heap; store linear/hash in Arena! */
};

/* Arena-backed open-addressed string -> uint32_t index table so CapClose needs
 * no explicit free and stays deterministic. */
typedef struct StrIdx {
    const char **keys;
    uint32_t *vals;
    uint32_t cap; /* power of 2 */
} StrIdx;

static uint64_t fnv1a_str(const char *s) {
    uint64_t h = UINT64_C(14695981039346656037);
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= UINT64_C(1099511628211);
    }
    return h;
}

static void sidx_init(StrIdx *t, Arena *a, uint32_t expect) {
    uint32_t cap = 16;
    while (cap < expect * 2 + 8)
        cap <<= 1;
    t->cap = cap;
    t->keys = (const char **)arena_alloc(a, cap * sizeof(const char *));
    t->vals = (uint32_t *)arena_alloc(a, cap * sizeof(uint32_t));
    memset(t->keys, 0, cap * sizeof(const char *));
}

static void sidx_put(StrIdx *t, const char *k, uint32_t v) {
    uint32_t mask = t->cap - 1u;
    uint32_t slot = (uint32_t)fnv1a_str(k) & mask;
    while (t->keys[slot]) {
        if (strcmp(t->keys[slot], k) == 0) {
            t->vals[slot] = v;
            return;
        }
        slot = (slot + 1u) & mask;
    }
    t->keys[slot] = k;
    t->vals[slot] = v;
}

static bool sidx_get(const StrIdx *t, const char *k, uint32_t *out) {
    uint32_t mask = t->cap - 1u;
    uint32_t slot = (uint32_t)fnv1a_str(k) & mask;
    while (t->keys[slot]) {
        if (strcmp(t->keys[slot], k) == 0) {
            *out = t->vals[slot];
            return true;
        }
        slot = (slot + 1u) & mask;
    }
    return false;
}

struct CapCloseImpl {
    CloseEntry *entries;
    uint32_t n;
    StrIdx idx;
};

typedef struct Frame {
    uint32_t v;
    uint32_t ei;
} Frame;

CapClose *caps_close(const Summary *unit, const Summary *const *imported,
                     size_t nimp, Arena *a) {
    uint32_t n_unit = unit ? summary_nfn(unit) : 0;
    uint32_t n_imp_fns = 0;
    size_t k;
    uint32_t i, e, total;
    struct CapCloseImpl *cc;
    StrIdx imp_idx;
    CapSet *imp_caps = NULL;

    if (!a)
        return NULL;

    for (k = 0; k < nimp; k++)
        if (imported && imported[k])
            n_imp_fns += summary_nfn(imported[k]);

    cc = (struct CapCloseImpl *)arena_alloc(a, sizeof *cc);
    memset(cc, 0, sizeof *cc);
    cc->n = n_unit;
    if (n_unit > 0)
        cc->entries = (CloseEntry *)arena_alloc(a, n_unit * sizeof(CloseEntry));
    sidx_init(&cc->idx, a, n_unit);

    for (i = 0; i < n_unit; i++) {
        const char *nm = summary_fn_name(unit, i);
        cc->entries[i].name = nm ? nm : "";
        cc->entries[i].closed = summary_fn_own(unit, i);
        if (nm)
            sidx_put(&cc->idx, nm, i);
    }

    /* Index imported summaries (already closed per unit). */
    sidx_init(&imp_idx, a, n_imp_fns);
    if (n_imp_fns > 0) {
        uint32_t pos = 0;
        imp_caps = (CapSet *)xcalloc(n_imp_fns, sizeof *imp_caps);
        for (k = 0; k < nimp; k++) {
            const Summary *im = imported ? imported[k] : NULL;
            uint32_t m = im ? summary_nfn(im) : 0;
            for (i = 0; i < m; i++) {
                const char *nm = summary_fn_name(im, i);
                imp_caps[pos] = summary_fn_own(im, i);
                if (nm)
                    sidx_put(&imp_idx, nm, pos);
                pos++;
            }
        }
    }

    /* Iterative Tarjan SCC over 0..n_unit-1. */
    total = n_unit;
    if (total > 0) {
        uint32_t *dfn = (uint32_t *)xcalloc(total, sizeof *dfn);
        uint32_t *low = (uint32_t *)xcalloc(total, sizeof *low);
        uint8_t *on_stk = (uint8_t *)xcalloc(total, sizeof *on_stk);
        uint32_t *tarjan_stk = (uint32_t *)xmalloc(total * sizeof *tarjan_stk);
        uint32_t *scc_id = (uint32_t *)xcalloc(total, sizeof *scc_id);
        uint32_t *scc_order = (uint32_t *)xmalloc(total * sizeof *scc_order);
        uint32_t *scc_off = (uint32_t *)xcalloc(total + 1u, sizeof *scc_off);
        Frame *call_stk = (Frame *)xmalloc(total * sizeof *call_stk);
        uint32_t t_top = 0, c_top = 0, timer = 0, nscc = 0, ord_pos = 0;

        for (i = 0; i < total; i++) {
            if (dfn[i] != 0)
                continue;
            dfn[i] = low[i] = ++timer;
            tarjan_stk[t_top++] = i;
            on_stk[i] = 1;
            call_stk[c_top++] = (Frame){ i, 0 };

            while (c_top > 0) {
                Frame *f = &call_stk[c_top - 1];
                uint32_t v = f->v;
                uint32_t ned = summary_fn_nedges(unit, v);

                if (f->ei < ned) {
                    const char *callee = summary_fn_edge(unit, v, f->ei++);
                    uint32_t w = 0;
                    if (!callee)
                        continue;
                    if (sidx_get(&cc->idx, callee, &w)) {
                        if (dfn[w] == 0) {
                            dfn[w] = low[w] = ++timer;
                            tarjan_stk[t_top++] = w;
                            on_stk[w] = 1;
                            call_stk[c_top++] = (Frame){ w, 0 };
                        } else if (on_stk[w] && dfn[w] < low[v]) {
                            low[v] = dfn[w];
                        }
                    }
                } else {
                    c_top--;
                    if (c_top > 0) {
                        uint32_t p = call_stk[c_top - 1].v;
                        if (low[v] < low[p])
                            low[p] = low[v];
                    }
                    if (low[v] == dfn[v]) {
                        scc_off[nscc] = ord_pos;
                        for (;;) {
                            uint32_t u = tarjan_stk[--t_top];
                            on_stk[u] = 0;
                            scc_id[u] = nscc;
                            scc_order[ord_pos++] = u;
                            if (u == v)
                                break;
                        }
                        nscc++;
                    }
                }
            }
        }
        scc_off[nscc] = ord_pos;

        /* Tarjan outputs SCCs in reverse topological order (callees before callers):
         * propagate closed capability sets in SCC order. */
        for (i = 0; i < nscc; i++) {
            uint32_t lo = scc_off[i], hi = scc_off[i + 1], idx;
            CapSet acc = 0;
            for (idx = lo; idx < hi; idx++) {
                uint32_t v = scc_order[idx];
                uint32_t ned = summary_fn_nedges(unit, v);
                acc |= cc->entries[v].closed;
                for (e = 0; e < ned; e++) {
                    const char *callee = summary_fn_edge(unit, v, e);
                    uint32_t w = 0;
                    if (!callee)
                        continue;
                    if (sidx_get(&cc->idx, callee, &w)) {
                        if (scc_id[w] != i)
                            acc |= cc->entries[w].closed;
                    } else if (n_imp_fns > 0 && sidx_get(&imp_idx, callee, &w)) {
                        acc |= imp_caps[w];
                    } else {
                        Cap lc = capmap_leaf(callee);
                        if (lc != CAP_COUNT)
                            acc |= CAPB(lc);
                    }
                }
            }
            for (idx = lo; idx < hi; idx++)
                cc->entries[scc_order[idx]].closed = acc;
        }

        free(dfn);
        free(low);
        free(on_stk);
        free(tarjan_stk);
        free(scc_id);
        free(scc_order);
        free(scc_off);
        free(call_stk);
    }

    free(imp_caps);
    return (CapClose *)cc;
}

CapSet caps_closed(const CapClose *cc_pub, const char *cname) {
    const struct CapCloseImpl *cc = (const struct CapCloseImpl *)cc_pub;
    uint32_t idx = 0;

    if (!cc || !cname || cc->n == 0)
        return 0;
    if (sidx_get(&cc->idx, cname, &idx))
        return cc->entries[idx].closed;
    return 0;
}
