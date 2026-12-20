#include "sumry.h"

#include <string.h>

/* Summary implementation (sumry.h).  A summary records, for each function of
   one unit, the capabilities the function uses directly and the C names it
   calls.  Everything is owned by the arena passed to summary_new(). */

typedef struct SumFn {
    const char *name;
    uint32_t own;
    const char **edges;
    uint32_t nedges, capedges;
} SumFn;

struct Summary {
    Arena *a;
    SumFn *fns;
    uint32_t nfn, capfn;
    uint32_t cur;
    bool has_cur;
};

typedef struct LeafPrefix {
    const char *prefix;
    Cap cap;
} LeafPrefix;

static const LeafPrefix leaf_prefixes[] = {
    { "sc_os_", CAP_OS },
    { "sc_env_", CAP_OS },
    { "sc_sig_", CAP_OS },
    { "sc_stdio_", CAP_OS },
    { "sc_fs_", CAP_FS },
    { "sc_proc_", CAP_PROC },
    { "sc_net_", CAP_NET },
    { "sc_time_", CAP_TIME },
    { "sc_gc_", CAP_GC },
    { "sc_dyn_", CAP_GC },
    { "sc_json_", CAP_GC },
    { "sc_math_", CAP_MATH },
    { "sc_thread_", CAP_THREAD },
    { "sc_task_", CAP_THREAD },
    { "sc_scope_", CAP_THREAD },
    { "sc_mutex_", CAP_THREAD },
    { "sc_rwlock_", CAP_THREAD },
    { "sc_cond_", CAP_THREAD },
    { "sc_atomic_", CAP_THREAD },
    { "sc_chan_", CAP_THREAD },
    { "sc_select", CAP_THREAD },
    { "sc_checkpoint", CAP_THREAD },
    { "sc_sleep_ms", CAP_THREAD }
};

static LeafCapFn leaf_fn_installed;

static const char *dup_arena(Arena *a, const char *s) {
    return arena_strndup(a, s ? s : "", s ? strlen(s) : 0);
}

Summary *summary_new(Arena *a) {
    Summary *s;

    if (!a)
        return NULL;
    s = arena_alloc(a, sizeof *s);
    s->a = a;
    s->fns = NULL;
    s->nfn = 0;
    s->capfn = 0;
    s->cur = 0;
    s->has_cur = false;
    return s;
}

static SumFn *find_fn(Summary *s, const char *name) {
    uint32_t i;

    for (i = 0; i < s->nfn; i++)
        if (s->fns[i].name && strcmp(s->fns[i].name, name) == 0)
            return &s->fns[i];
    return NULL;
}

void summary_fn(Summary *s, const char *cname) {
    SumFn *f;

    if (!s || !cname || !*cname) {
        if (s)
            s->has_cur = false;
        return;
    }
    f = find_fn(s, cname);
    if (!f) {
        if (s->nfn == s->capfn) {
            uint32_t cap = (uint32_t)base_cap_grow(s->capfn, (size_t)s->nfn + 1,
                                                    sizeof *s->fns,
                                                    "summary functions");
            SumFn *v = arena_alloc(s->a, (size_t)cap * sizeof *v);

            if (s->nfn)
                memcpy(v, s->fns, (size_t)s->nfn * sizeof *v);
            s->fns = v;
            s->capfn = cap;
        }
        f = &s->fns[s->nfn++];
        memset(f, 0, sizeof *f);
        f->name = dup_arena(s->a, cname);
    }
    s->cur = (uint32_t)(f - s->fns);
    s->has_cur = true;
}

void summary_use(Summary *s, Cap c) {
    if (!s || !s->has_cur || (unsigned)c >= (unsigned)CAP_COUNT)
        return;
    s->fns[s->cur].own |= 1u << (unsigned)c;
}

static bool edge_has(const SumFn *f, const char *callee) {
    uint32_t i;

    for (i = 0; i < f->nedges; i++)
        if (f->edges[i] && strcmp(f->edges[i], callee) == 0)
            return true;
    return false;
}

void summary_call(Summary *s, const char *callee_cname) {
    SumFn *f;

    if (!s || !s->has_cur || !callee_cname || !*callee_cname)
        return;
    f = &s->fns[s->cur];
    if (edge_has(f, callee_cname))
        return;
    if (f->nedges == f->capedges) {
        uint32_t cap = (uint32_t)base_cap_grow(f->capedges, (size_t)f->nedges + 1,
                                               sizeof *f->edges,
                                               "summary call edges");
        const char **v = arena_alloc(s->a, (size_t)cap * sizeof *v);

        if (f->nedges)
            memcpy(v, f->edges, (size_t)f->nedges * sizeof *v);
        f->edges = v;
        f->capedges = cap;
    }
    f->edges[f->nedges++] = dup_arena(s->a, callee_cname);
}

Cap summary_leaf_cap(const char *foreign_cname) {
    size_t i;

    if (!foreign_cname || !*foreign_cname)
        return CAP_COUNT;
    if (leaf_fn_installed)
        return leaf_fn_installed(foreign_cname);
    for (i = 0; i < sizeof leaf_prefixes / sizeof leaf_prefixes[0]; i++) {
        size_t n = strlen(leaf_prefixes[i].prefix);

        if (strncmp(foreign_cname, leaf_prefixes[i].prefix, n) == 0)
            return leaf_prefixes[i].cap;
    }
    return CAP_COUNT;
}

void summary_set_leaf_fn(LeafCapFn fn) {
    leaf_fn_installed = fn;
}

uint32_t summary_nfn(const Summary *s) {
    return s ? s->nfn : 0;
}

const char *summary_fn_name(const Summary *s, uint32_t fn) {
    if (!s || fn >= s->nfn)
        return NULL;
    return s->fns[fn].name;
}

uint32_t summary_fn_own(const Summary *s, uint32_t fn) {
    if (!s || fn >= s->nfn)
        return 0;
    return s->fns[fn].own;
}

uint32_t summary_fn_nedges(const Summary *s, uint32_t fn) {
    if (!s || fn >= s->nfn)
        return 0;
    return s->fns[fn].nedges;
}

const char *summary_fn_edge(const Summary *s, uint32_t fn, uint32_t edge) {
    if (!s || fn >= s->nfn || edge >= s->fns[fn].nedges)
        return NULL;
    return s->fns[fn].edges[edge];
}
