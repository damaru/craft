#include "core.h"

#include <stdlib.h>
#include <string.h>

/* Hash-consed Core IR arena + open-addressing deduplication table. */

typedef struct CStrEntry {
    const uint8_t *bytes;
    size_t len;
} CStrEntry;

struct Core {
    Arena *ar;
    Interner *in;

    CNode *nodes;   /* 1-based: nodes[0] is CK_NONE sentinel */
    uint32_t n;
    uint32_t cap;

    uint32_t *ht;   /* open-addressing hash table storing CId (0 = empty) */
    uint32_t ht_cap;

    CStrEntry *strs;
    uint32_t nstrs;
    uint32_t cap_strs;

    CEnumDecl *enums;
    uint32_t nenums;
    uint32_t cap_enums;

    CStructDecl *structs;
    uint32_t nstructs;
    uint32_t cap_structs;
};

static uint64_t fnv_mix(uint64_t h, uint64_t x) {
    h ^= x;
    h *= UINT64_C(1099511628211);
    return h;
}

static uint64_t hash_node(CKind k, CId ty, COp op, uint64_t lit, Sym name,
                          const CId *kid, uint32_t n) {
    uint64_t h = UINT64_C(14695981039346656037);
    uint32_t i;

    h = fnv_mix(h, (uint64_t)k);
    h = fnv_mix(h, (uint64_t)ty);
    h = fnv_mix(h, (uint64_t)op);
    h = fnv_mix(h, lit);
    /* Alpha-equivalence: ignore source binder name for de Bruijn binders. */
    if (k != CK_LAM && k != CK_FORALL && k != CK_EXISTS && k != CK_PLAM)
        h = fnv_mix(h, (uint64_t)name);
    h = fnv_mix(h, (uint64_t)n);
    for (i = 0; i < n; i++)
        h = fnv_mix(h, (uint64_t)kid[i]);
    return h;
}

static bool node_eq(const CNode *a, CKind k, CId ty, COp op, uint64_t lit,
                    Sym name, const CId *kid, uint32_t n) {
    uint32_t i;

    if (a->k != k || a->ty != ty || a->op != op || a->lit != lit || a->n != n)
        return false;
    if (k != CK_LAM && k != CK_FORALL && k != CK_EXISTS && k != CK_PLAM) {
        if (a->name != name)
            return false;
    }
    for (i = 0; i < n; i++) {
        if (a->kid[i] != kid[i])
            return false;
    }
    return true;
}

static void ht_grow(Core *c) {
    uint32_t ncap = c->ht_cap ? c->ht_cap * 2 : 128;
    uint32_t *nht = (uint32_t *)base_calloc_n(ncap, sizeof *nht, "core ht");
    uint32_t mask = ncap - 1;
    uint32_t i;

    for (i = 1; i < c->n; i++) {
        const CNode *nd = &c->nodes[i];
        uint32_t slot = (uint32_t)hash_node(nd->k, nd->ty, nd->op, nd->lit,
                                            nd->name, nd->kid, nd->n) & mask;

        while (nht[slot])
            slot = (slot + 1) & mask;
        nht[slot] = i;
    }
    free(c->ht);
    c->ht = nht;
    c->ht_cap = ncap;
}

Core *core_new(Arena *a, Interner *in) {
    Core *c = (Core *)xcalloc(1, sizeof *c);

    c->ar = a;
    c->in = in;
    c->cap = 128;
    c->nodes = (CNode *)base_calloc_n(c->cap, sizeof *c->nodes, "core nodes");
    c->n = 1; /* index 0 reserved as CK_NONE */
    ht_grow(c);
    return c;
}

void core_free(Core *c) {
    if (!c)
        return;
    free(c->nodes);
    free(c->ht);
    free(c->strs);
    free(c->enums);
    free(c->structs);
    free(c);
}

Arena *core_arena(Core *c) { return c ? c->ar : NULL; }
Interner *core_interner(Core *c) { return c ? c->in : NULL; }

CId core_mk(Core *c, CKind k, CId ty, COp op, uint64_t lit, Sym name,
            const CId *kid, uint32_t n, Pos at) {
    uint64_t h;
    uint32_t mask, slot;
    CId *kcopy = NULL;

    if (!c || k == CK_NONE)
        return 0;
    if ((c->n + 1) * 10 >= c->ht_cap * 7)
        ht_grow(c);
    h = hash_node(k, ty, op, lit, name, kid, n);
    mask = c->ht_cap - 1;
    slot = (uint32_t)h & mask;
    while (c->ht[slot]) {
        CId id = c->ht[slot];
        if (node_eq(&c->nodes[id], k, ty, op, lit, name, kid, n))
            return id;
        slot = (slot + 1) & mask;
    }
    if (c->n == c->cap) {
        size_t ncap = base_cap_grow(c->cap, c->n + 1, sizeof *c->nodes, "core nodes");
        c->nodes = (CNode *)base_realloc_n(c->nodes, ncap, sizeof *c->nodes, "core nodes");
        c->cap = (uint32_t)ncap;
    }
    if (n > 0) {
        kcopy = (CId *)arena_alloc(c->ar, n * sizeof *kcopy);
        memcpy(kcopy, kid, n * sizeof *kcopy);
    }
    {
        CId id = c->n++;
        CNode *nd = &c->nodes[id];
        nd->k = k;
        nd->ty = ty;
        nd->op = op;
        nd->lit = lit;
        nd->name = name;
        nd->n = n;
        nd->kid = kcopy;
        nd->at = at;
        c->ht[slot] = id;
        return id;
    }
}

CId core_mk_str(Core *c, const uint8_t *bytes, size_t len, Pos at) {
    uint32_t i;
    uint8_t *copy;

    if (!c)
        return 0;
    for (i = 0; i < c->nstrs; i++) {
        if (c->strs[i].len == len &&
            (len == 0 || memcmp(c->strs[i].bytes, bytes, len) == 0))
            return core_mk(c, CK_LIT_STR, core_ty_prim(c, CTY_STR), OP_NONE, i, 0, NULL, 0, at);
    }
    if (c->nstrs == c->cap_strs) {
        size_t ncap = base_cap_grow(c->cap_strs, c->nstrs + 1, sizeof *c->strs, "core strs");
        c->strs = (CStrEntry *)base_realloc_n(c->strs, ncap, sizeof *c->strs, "core strs");
        c->cap_strs = (uint32_t)ncap;
    }
    copy = (uint8_t *)arena_alloc(c->ar, len + 1);
    if (len)
        memcpy(copy, bytes, len);
    copy[len] = 0;
    i = c->nstrs++;
    c->strs[i].bytes = copy;
    c->strs[i].len = len;
    return core_mk(c, CK_LIT_STR, core_ty_prim(c, CTY_STR), OP_NONE, i, 0, NULL, 0, at);
}

const uint8_t *core_str_bytes(const Core *c, CId id, size_t *out_len) {
    const CNode *nd = core_get(c, id);

    if (!nd || nd->k != CK_LIT_STR || nd->lit >= c->nstrs) {
        if (out_len)
            *out_len = 0;
        return NULL;
    }
    if (out_len)
        *out_len = c->strs[nd->lit].len;
    return c->strs[nd->lit].bytes;
}

const CNode *core_get(const Core *c, CId id) {
    if (!c || id == 0 || id >= c->n)
        return NULL;
    return &c->nodes[id];
}

uint32_t core_count(const Core *c) {
    return c ? (c->n > 0 ? c->n - 1 : 0) : 0;
}

static bool binds_de_bruijn(CKind k) {
    return k == CK_LAM || k == CK_FORALL || k == CK_EXISTS || k == CK_PLAM;
}

CId core_shift(Core *c, CId t, int d, uint32_t cutoff) {
    const CNode *nd = core_get(c, t);
    CNode node;
    CId stack_kids[16];
    CId *kids = stack_kids;
    bool changed = false;
    uint32_t i;
    CId res;

    if (!nd || d == 0 || nd->k == CK_TYPE)
        return t;
    node = *nd;
    if (node.k == CK_BVAR) {
        if (node.lit >= cutoff) {
            int64_t nv = (int64_t)node.lit + (int64_t)d;
            if (nv < 0)
                nv = 0;
            return core_mk(c, CK_BVAR, node.ty, OP_NONE, (uint64_t)nv, 0, NULL, 0, node.at);
        }
        return t;
    }
    if (node.n == 0)
        return t;
    if (node.n > 16)
        kids = (CId *)xmalloc(node.n * sizeof *kids);
    for (i = 0; i < node.n; i++) {
        uint32_t cut = cutoff;
        if (binds_de_bruijn(node.k) && i == 1)
            cut = cutoff + 1;
        kids[i] = core_shift(c, node.kid[i], d, cut);
        if (kids[i] != node.kid[i])
            changed = true;
    }
    res = changed ? core_mk(c, node.k, node.ty, node.op, node.lit, node.name, kids, node.n, node.at) : t;
    if (kids != stack_kids)
        free(kids);
    return res;
}

CId core_subst_bvar(Core *c, CId t, uint32_t idx, CId by) {
    const CNode *nd = core_get(c, t);
    CNode node;
    CId stack_kids[16];
    CId *kids = stack_kids;
    bool changed = false;
    uint32_t i;
    CId res;

    if (!nd || nd->k == CK_TYPE)
        return t;
    node = *nd;
    if (node.k == CK_BVAR) {
        if (node.lit == idx)
            return by;
        if (node.lit > idx)
            return core_mk(c, CK_BVAR, node.ty, OP_NONE, node.lit - 1, 0, NULL, 0, node.at);
        return t;
    }
    if (node.n == 0)
        return t;
    if (node.n > 16)
        kids = (CId *)xmalloc(node.n * sizeof *kids);
    for (i = 0; i < node.n; i++) {
        if (binds_de_bruijn(node.k) && i == 1)
            kids[i] = core_subst_bvar(c, node.kid[i], idx + 1, core_shift(c, by, 1, 0));
        else
            kids[i] = core_subst_bvar(c, node.kid[i], idx, by);
        if (kids[i] != node.kid[i])
            changed = true;
    }
    res = changed ? core_mk(c, node.k, node.ty, node.op, node.lit, node.name, kids, node.n, node.at) : t;
    if (kids != stack_kids)
        free(kids);
    return res;
}

CId core_subst(Core *c, CId t, VarId v, CId by) {
    const CNode *nd = core_get(c, t);
    CNode node;
    CId stack_kids[16];
    CId *kids = stack_kids;
    bool changed = false;
    uint32_t i;
    CId res;

    if (!nd || nd->k == CK_TYPE)
        return t;
    node = *nd;
    if (node.k == CK_VAR)
        return (node.lit == (uint64_t)v) ? by : t;
    if (node.n == 0)
        return t;
    if (node.n > 16)
        kids = (CId *)xmalloc(node.n * sizeof *kids);
    for (i = 0; i < node.n; i++) {
        if (node.k == CK_LET && i == 1 && node.lit == (uint64_t)v) {
            kids[i] = node.kid[i];
        } else if (binds_de_bruijn(node.k) && i == 1) {
            kids[i] = core_subst(c, node.kid[i], v, core_shift(c, by, 1, 0));
        } else {
            kids[i] = core_subst(c, node.kid[i], v, by);
        }
        if (kids[i] != node.kid[i])
            changed = true;
    }
    res = changed ? core_mk(c, node.k, node.ty, node.op, node.lit, node.name, kids, node.n, node.at) : t;
    if (kids != stack_kids)
        free(kids);
    return res;
}

bool core_has_var(const Core *c, CId t, VarId v) {
    const CNode *nd = core_get(c, t);
    uint32_t i;

    if (!nd || nd->k == CK_TYPE)
        return false;
    if (nd->k == CK_VAR)
        return nd->lit == (uint64_t)v;
    for (i = 0; i < nd->n; i++) {
        if (nd->k == CK_LET && i == 1 && nd->lit == (uint64_t)v)
            continue;
        if (core_has_var(c, nd->kid[i], v))
            return true;
    }
    return false;
}

void core_reg_enum(Core *c, const CEnumDecl *d) {
    uint32_t i;

    if (!c || !d)
        return;
    for (i = 0; i < c->nenums; i++) {
        if (c->enums[i].name == d->name) {
            c->enums[i] = *d;
            return;
        }
    }
    if (c->nenums == c->cap_enums) {
        size_t ncap = base_cap_grow(c->cap_enums, c->nenums + 1, sizeof *c->enums, "core enums");
        c->enums = (CEnumDecl *)base_realloc_n(c->enums, ncap, sizeof *c->enums, "core enums");
        c->cap_enums = (uint32_t)ncap;
    }
    c->enums[c->nenums++] = *d;
}

const CEnumDecl *core_find_enum(const Core *c, Sym name) {
    uint32_t i;

    if (!c)
        return NULL;
    for (i = 0; i < c->nenums; i++)
        if (c->enums[i].name == name)
            return &c->enums[i];
    return NULL;
}

uint32_t core_enum_count(const Core *c) { return c ? c->nenums : 0; }
const CEnumDecl *core_enum_at(const Core *c, uint32_t i) {
    return (c && i < c->nenums) ? &c->enums[i] : NULL;
}

void core_reg_struct(Core *c, const CStructDecl *d) {
    uint32_t i;

    if (!c || !d)
        return;
    for (i = 0; i < c->nstructs; i++) {
        if (c->structs[i].name == d->name) {
            c->structs[i] = *d;
            return;
        }
    }
    if (c->nstructs == c->cap_structs) {
        size_t ncap = base_cap_grow(c->cap_structs, c->nstructs + 1, sizeof *c->structs, "core structs");
        c->structs = (CStructDecl *)base_realloc_n(c->structs, ncap, sizeof *c->structs, "core structs");
        c->cap_structs = (uint32_t)ncap;
    }
    c->structs[c->nstructs++] = *d;
}

const CStructDecl *core_find_struct(const Core *c, Sym name) {
    uint32_t i;

    if (!c)
        return NULL;
    for (i = 0; i < c->nstructs; i++)
        if (c->structs[i].name == name)
            return &c->structs[i];
    return NULL;
}

uint32_t core_struct_count(const Core *c) { return c ? c->nstructs : 0; }
const CStructDecl *core_struct_at(const Core *c, uint32_t i) {
    return (c && i < c->nstructs) ? &c->structs[i] : NULL;
}
