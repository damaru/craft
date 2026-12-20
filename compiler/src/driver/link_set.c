/* The linked set of a program: selected bindings ∩ bindings used by the
   functions reachable from the entry point.  The reachability closure is
   computed over the per-function summaries (`@fnsum`), with the direct
   capability bits recorded by the emitter and the stub leaf table for calls
   to foreign binding functions. */

#include "link.h"

#include <stdlib.h>
#include <string.h>

#include "driver/paths.h"
#include "sema/fsutil.h"

typedef struct Rec {
    const Summary *s;
    uint32_t fn;
    const char *name;
} Rec;

static const char *binding_name(const TargetCfg *c, int idx) {
    const char *b;

    if (!c)
        return NULL;
    b = c->binding_path[idx];
    return b && *b ? b : NULL;
}

static bool is_none_name(const char *b) {
    return b && strcmp(b, "none") == 0;
}

static bool gc_selected(const TargetCfg *c) {
    const char *b;

    if (!c || c->gc_binding == BIND_NONE)
        return false;
    b = binding_name(c, 0);
    return !is_none_name(b);
}

static bool thread_selected(const TargetCfg *c) {
    const char *b;

    if (!c || c->thread_binding == BIND_NONE)
        return false;
    b = binding_name(c, 1);
    return !is_none_name(b);
}

static bool os_selected(const TargetCfg *c) {
    const char *b;

    if (!c || !c->hosted || c->os_binding == BIND_NONE)
        return false;
    b = binding_name(c, 2);
    return !is_none_name(b);
}

static bool math_selected(const TargetCfg *c) {
    const char *b;

    if (!c || c->math_binding == BIND_NONE)
        return false;
    b = binding_name(c, 3);
    return !is_none_name(b);
}

static bool thread_archive_present(const char *name) {
    Paths p;
    char *path;
    bool ok = false;

    if (!name || !*name)
        return false;
    if (!paths_find(NULL, &p))
        return false;
    path = paths_rt_archive(&p, "thread", name);
    if (path) {
        ok = true;
        free(path);
    }
    paths_free(&p);
    return ok;
}

/* A PATH binding names a directory; its archive component is the last path
   component.  Built-in names are returned unchanged. */
static const char *thread_file_name(const char *name) {
    const char *slash;

    if (!name)
        return NULL;
    slash = strrchr(name, '/');
    return slash ? slash + 1 : name;
}

static bool link_set_compute_impl(const Summary *const *units, size_t n,
                                  const char *entry, const TargetCfg *c,
                                  bool all_objects, LinkSet *out) {
    Rec *recs;
    bool *seen;
    uint32_t *queue;
    size_t total = 0, nr = 0, head = 0, tail = 0;
    size_t i, j;
    uint32_t own = 0;
    bool used_gc = false, used_thread = false, used_os = false, used_math = false;
    const char *entry_name = entry && *entry ? entry : "main";

    if (!out)
        return false;
    memset(out, 0, sizeof *out);
    if (units)
        for (i = 0; i < n; i++)
            if (units[i])
                total += summary_nfn(units[i]);
    if (total == 0)
        return true;

    recs = xcalloc(total, sizeof *recs);
    for (i = 0; i < n; i++) {
        const Summary *s = units[i];

        if (!s)
            continue;
        for (j = 0; j < summary_nfn(s); j++) {
            recs[nr].s = s;
            recs[nr].fn = (uint32_t)j;
            recs[nr].name = summary_fn_name(s, (uint32_t)j);
            nr++;
        }
    }
    seen = xcalloc(total, sizeof *seen);
    queue = xmalloc(total * sizeof *queue);

    if (all_objects) {
        /* Every compiled unit is one C object on the link line, so every
           function it contains (even one unreachable from the entry) keeps
           its undefined binding references.  Include the direct capability
           uses of all functions so those archives are on the line too. */
        for (i = 0; i < nr; i++)
            own |= summary_fn_own(recs[i].s, recs[i].fn);
    } else {
        for (i = 0; i < nr; i++) {
            if (recs[i].name && strcmp(recs[i].name, entry_name) == 0 && !seen[i]) {
                seen[i] = true;
                queue[tail++] = (uint32_t)i;
            }
        }
    }

    while (head < tail) {
        uint32_t idx = queue[head++];
        uint32_t nedges, e;

        own |= summary_fn_own(recs[idx].s, recs[idx].fn);
        nedges = summary_fn_nedges(recs[idx].s, recs[idx].fn);
        for (e = 0; e < nedges; e++) {
            const char *callee = summary_fn_edge(recs[idx].s, recs[idx].fn, e);
            Cap leaf;

            if (!callee)
                continue;
            leaf = summary_leaf_cap(callee);
            if (leaf >= 0 && leaf < CAP_COUNT)
                own |= 1u << (unsigned)leaf;
            for (i = 0; i < nr; i++) {
                if (!seen[i] && recs[i].name && strcmp(recs[i].name, callee) == 0) {
                    seen[i] = true;
                    queue[tail++] = (uint32_t)i;
                }
            }
        }
    }

    if (own & (1u << CAP_GC))
        used_gc = true;
    if (own & (1u << CAP_MATH))
        used_math = true;
    if (own & (1u << CAP_THREAD))
        used_thread = true;
    if (own & ((1u << CAP_OS) | (1u << CAP_FS) | (1u << CAP_PROC) |
               (1u << CAP_NET) | (1u << CAP_TIME))) {
        used_os = true;
        used_thread = true;
    }

    if (used_gc && gc_selected(c))
        out->gc = true;
    if (used_math && math_selected(c))
        out->math = true;
    if (used_os && os_selected(c)) {
        const char *b = binding_name(c, 2);

        out->os = true;
        out->os_name = (char *)(b ? b : "posix");
    }
    if (used_thread || out->os) {
        const char *want = NULL;
        const char *chosen;
        const char *fname;

        if (thread_selected(c)) {
            want = binding_name(c, 1);
            if (!want)
                want = "posix";
        }
        if (want && strcmp(want, "none") == 0)
            want = NULL;
        chosen = want ? want : "single";
        fname = thread_file_name(chosen);
        if (want && strcmp(chosen, "single") != 0 &&
            !thread_archive_present(fname)) {
            chosen = "single";
            out->fell_back = true;
        } else if (!want) {
            chosen = "single";
            out->fell_back = true;
        }
        out->thread = true;
        out->thread_name = (char *)chosen;
    }

    free(queue);
    free(seen);
    free(recs);
    return true;
}

bool link_set_compute(const Summary *const *units, size_t n, const char *entry,
                      const TargetCfg *c, LinkSet *out) {
    return link_set_compute_impl(units, n, entry, c, false, out);
}

bool link_set_compute_objects(const Summary *const *units, size_t n,
                              const char *entry, const TargetCfg *c,
                              LinkSet *out) {
    return link_set_compute_impl(units, n, entry, c, true, out);
}
