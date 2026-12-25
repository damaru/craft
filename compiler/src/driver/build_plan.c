/* Build planning: the import closure of a program, its dependency order and
   the staleness of each unit. Staleness itself is the resolver's `sci_stale`
   decision (the same one `ensure_current` acts on); this file only turns
   the answer into a plan: a stale unit with source is rebuilt, --no-rebuild
   turns it into E404, and a unit with no source to rebuild under a changed
   configuration is E406. */

#include "build.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/codes.h"
#include "base/diag.h"
#include "sema/ast_view.h"
#include "sema/fsutil.h"
#include "sema/hir.h"
#include "lower/view.h"
#include "sema/interface.h"
#include "sema/modules.h"
#include "sema/modules.h"
#include "sema/sci_doc.h"
#include "sema/sema.h"
#include "syntax/ast.h"

typedef struct PlanNode PlanNode;

struct PlanNode {
    char *key;                  /* plan arena: canonical identity */
    const char *src_path;       /* source path; may not exist for a prebuilt unit */
    const char *iface_path;     /* interface path */
    const char *rel;            /* display / relative path */
    const char *name;           /* unique output stem */
    Module *mod;
    const Sci *sci;
    PlanNode **deps;
    size_t ndeps, capdeps;
    PlanNode *dfs_parent;
    int dfs_state;              /* 0 unseen, 1 on stack, 2 done */
    int state;                  /* BuildUnitState */
    int why_reason;
    const char *why_what;
    bool has_source;
    bool propagated;
    bool skip;
    bool provided;
};

struct BuildPlan {
    Sema *s;
    Arena *arena;
    PlanNode **discovered;
    size_t ndisc, capdisc;
    PlanNode **order;
    size_t norder, caporder;
    bool failed;
};

static char *dup_arena(Arena *a, const char *s) {
    return s ? arena_strndup(a, s, strlen(s)) : NULL;
}

static void plan_error(BuildPlan *p, unsigned code, Pos at, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(p->s->diags, SEV_ERROR, code, at, "%s", buf);
    p->failed = true;
}

static PlanNode *plan_find(BuildPlan *p, const char *key) {
    size_t i;

    if (!key)
        return NULL;
    for (i = 0; i < p->ndisc; i++)
        if (p->discovered[i]->key && strcmp(p->discovered[i]->key, key) == 0)
            return p->discovered[i];
    return NULL;
}

static PlanNode *plan_add_node(BuildPlan *p, const char *key) {
    PlanNode *n;

    if (p->ndisc == p->capdisc) {
        p->capdisc = p->capdisc ? p->capdisc * 2 : 8;
        p->discovered = xrealloc(p->discovered, p->capdisc * sizeof *p->discovered);
    }
    n = arena_alloc(p->arena, sizeof *n);
    memset(n, 0, sizeof *n);
    n->key = dup_arena(p->arena, key ? key : "");
    p->discovered[p->ndisc++] = n;
    return n;
}

static void plan_add_order(BuildPlan *p, PlanNode *n) {
    if (p->norder == p->caporder) {
        p->caporder = p->caporder ? p->caporder * 2 : 8;
        p->order = xrealloc(p->order, p->caporder * sizeof *p->order);
    }
    p->order[p->norder++] = n;
}

static void node_add_dep(PlanNode *n, PlanNode *dep) {
    size_t i;

    for (i = 0; i < n->ndeps; i++)
        if (n->deps[i] == dep)
            return;
    if (n->ndeps == n->capdeps) {
        n->capdeps = n->capdeps ? n->capdeps * 2 : 4;
        n->deps = xrealloc(n->deps, n->capdeps * sizeof *n->deps);
    }
    n->deps[n->ndeps++] = dep;
}

static const char *src_path_of(const Module *m) {
    if (!m)
        return NULL;
    return m->real ? m->real : m->path;
}

/* `foo.craft` -> `foo.crafti`; any other spelling gains `.crafti`. */
static char *to_sci_name(const char *name) {
    size_t n = strlen(name);
    char *q;

    if (n >= 6 && strcmp(name + n - 6, ".craft") == 0) {
        q = xmalloc(n + 2);
        memcpy(q, name, n);
        q[n] = 'i';
        q[n + 1] = '\0';
        return q;
    }
    q = xmalloc(n + 8);
    memcpy(q, name, n);
    memcpy(q + n, ".crafti", 7);
    q[n + 7] = '\0';
    return q;
}

/* The source spelling that belongs to an interface path: `x.crafti` -> `x.craft`. */
static char *to_src_path(const char *ipath) {
    size_t n = strlen(ipath);
    char *q;

    if (n >= 7 && strcmp(ipath + n - 7, ".crafti") == 0) {
        q = xmalloc(n);
        memcpy(q, ipath, n - 1);
        q[n - 1] = '\0';
        return q;
    }
    q = xmalloc(n + 7);
    memcpy(q, ipath, n);
    memcpy(q + n, ".craft", 6);
    q[n + 6] = '\0';
    return q;
}

static Module *module_for_source(BuildPlan *p, const ModSearch *ms, Pos pos) {
    ModFind mf;
    Module *m;

    memset(&mf, 0, sizeof mf);
    mf.path = ms->path;
    mf.real = ms->real;
    mf.root = ms->root;
    mf.rel = ms->rel;
    mf.tried = ms->tried;
    mf.ntried = ms->ntried;
    mf.sys = ms->root_kind == MOD_ROOT_STD;
    m = modules_load(p->s, &mf, pos);
    if (!m || !m->unit || !m->unit->ast) {
        plan_error(p, E_200, pos, "cannot read module '%s'", ms->path ? ms->path : "?");
        return NULL;
    }
    return m;
}

static PlanNode *node_for_source(BuildPlan *p, Module *m, Pos pos) {
    const char *key = src_path_of(m);
    PlanNode *n = plan_find(p, key);
    char *ip;

    (void)pos;
    if (n)
        return n;
    n = plan_add_node(p, key);
    n->mod = m;
    n->src_path = dup_arena(p->arena, key);
    n->rel = dup_arena(p->arena, m->rel ? m->rel : (m->path ? m->path : key));
    n->has_source = n->src_path && fs_is_regular(n->src_path);
    ip = iface_path_for(p->s, m);
    n->iface_path = dup_arena(p->arena, ip);
    free(ip);
    if (!n->iface_path)
        n->iface_path = dup_arena(p->arena, "");
    return n;
}

/* A unit present only as an interface (no source to rebuild it). */
static PlanNode *node_for_interface(BuildPlan *p, const ModSearch *ms, Pos pos) {
    const char *key = ms->real ? ms->real : ms->path;
    PlanNode *n = plan_find(p, key);
    char *src, *rel;
    Module *m;

    (void)pos;
    if (n)
        return n;
    src = to_src_path(ms->path ? ms->path : key);
    n = plan_add_node(p, key);
    n->src_path = dup_arena(p->arena, src);
    n->iface_path = dup_arena(p->arena, ms->path ? ms->path : key);
    if (ms->rel) {
        rel = (strlen(ms->rel) >= 7 && strcmp(ms->rel + strlen(ms->rel) - 7, ".crafti") == 0)
                  ? to_src_path(ms->rel) : NULL;
    } else {
        rel = NULL;
    }
    if (rel) {
        n->rel = dup_arena(p->arena, rel);
        free(rel);
    } else {
        n->rel = dup_arena(p->arena, ms->rel ? ms->rel : n->src_path);
    }
    m = arena_alloc(p->s->arena, sizeof *m);
    memset(m, 0, sizeof *m);
    m->path = arena_strndup(p->s->arena, n->src_path, strlen(n->src_path));
    m->real = m->path;
    m->root = ms->root;
    m->rel = n->rel ? arena_strndup(p->s->arena, n->rel, strlen(n->rel)) : NULL;
    m->in_std = ms->root_kind == MOD_ROOT_STD;
    m->provided = m->in_std;
    m->is_c = false;
    n->mod = m;
    n->has_source = false;
    free(src);
    return n;
}

static PlanNode *resolve_import(BuildPlan *p, PlanNode *from, const char *name,
                                bool quoted, Pos pos) {
    Sema *s = p->s;
    const char *base = from->has_source ? from->src_path : from->iface_path;
    char *dir = base ? fs_dirname(base) : NULL;
    ModSearch ms;
    PlanNode *n;

    if (modules_search(s, dir, name, quoted ? 1 : 0, &ms) == 0) {
        Module *m = module_for_source(p, &ms, pos);
        free(dir);
        if (!m)
            return NULL;
        n = node_for_source(p, m, pos);
        return n;
    }
    {
        char *sci_name = to_sci_name(name);

        if (modules_search(s, dir, sci_name, quoted ? 1 : 0, &ms) == 0) {
            n = node_for_interface(p, &ms, pos);
            free(sci_name);
            free(dir);
            return n;
        }
        free(sci_name);
    }
    /* The import may already be loaded as an interface-only module in a
       hand-assembled test; report the resolver's E200 when nothing resolves. */
    plan_error(p, E_200, pos, "cannot find module '%s'", name ? name : "?");
    free(dir);
    return NULL;
}

static void cycle_error(BuildPlan *p, PlanNode *n) {
    const char *label = n->rel && *n->rel ? n->rel : (n->src_path ? n->src_path : "?");

    plan_error(p, E_202, (Pos){ 0, 0 }, "import cycle: %s", label);
}

static void visit_node(BuildPlan *p, PlanNode *n) {
    Sema *s = p->s;
    uint32_t i;

    if (!n)
        return;
    if (n->dfs_state == 1) {
        cycle_error(p, n);
        return;
    }
    if (n->dfs_state == 2)
        return;
    n->dfs_state = 1;

    if (n->has_source && n->mod && n->mod->unit && n->mod->unit->ast) {
        const HirUnit *hu = n->mod->unit;
        const Node *file = hu->ast;

        /* A unit processed by sema records the imports that actually entered
           its program, including imports in the selected branch of an
           item-level `when` (and only that branch). Unprocessed units still
           fall back to their source imports. */
        if (hu->nimports > 0) {
            for (i = 0; i < hu->nimports; i++) {
                const ImportRec *ir = &hu->imports[i];
                PlanNode *dep;

                if (!ir->mod || ir->mod->is_c)
                    continue;
                dep = node_for_source(p, ir->mod, ir->pos);
                node_add_dep(n, dep);
                if (dep->dfs_state == 1)
                    cycle_error(p, dep);
                else {
                    dep->dfs_parent = n;
                    visit_node(p, dep);
                }
            }
        } else {
            for (i = 0; i < file->list.n; i++) {
                const Node *node = file->list.v[i];
                const Node *pp;
                const char *name;
                bool quoted;
                PlanNode *dep;

                if (!node || node->kind != NK_IMPORT)
                    continue;
                if (node->aux == IMP_CINCLUDE)
                    continue;
                pp = import_path(node);
                if (!pp)
                    continue;
                if (pp->kind == NK_STRING) {
                    name = intern_str(s->in, pp->name, NULL);
                    quoted = true;
                } else if (pp->kind == NK_BARE_PATH) {
                    const Node *c;

                    /* A bare path that names a top-level const is the computed
                       include(CONST) form; skip it rather than searching for a
                       module with the const's name. It resolves through sema. */
                    bool is_const = false;

                    for (uint32_t k = 0; file && k < file->list.n; k++) {
                        c = file->list.v[k];
                        if (c && c->kind == NK_CONST && c->name == pp->name) {
                            is_const = true;
                            break;
                        }
                    }
                    if (is_const)
                        continue;
                    name = intern_str(s->in, pp->name, NULL);
                    quoted = false;
                } else {
                    continue;
                }
                dep = resolve_import(p, n, name, quoted, node_pos(node));
                if (!dep)
                    continue;
                node_add_dep(n, dep);
                if (dep->dfs_state == 1)
                    cycle_error(p, dep);
                else {
                    dep->dfs_parent = n;
                    visit_node(p, dep);
                }
            }
        }
    } else if (n->mod) {
        Sci *sc = (Sci *)n->sci;

        if (!sc && n->iface_path && fs_is_regular(n->iface_path))
            sc = iface_load(s, n->iface_path);
        n->sci = sc;
        if (sc) {
            for (i = 0; i < sc->nimports; i++) {
                const SciImport *im = &sc->imports[i];
                const char *name = im->name ? im->name : im->rel;
                PlanNode *dep;

                if (!name)
                    continue;
                dep = resolve_import(p, n, name, im->quoted, (Pos){ 0, 0 });
                if (!dep)
                    continue;
                node_add_dep(n, dep);
                if (dep->dfs_state == 1)
                    cycle_error(p, dep);
                else {
                    dep->dfs_parent = n;
                    visit_node(p, dep);
                }
            }
        }
    }
    n->dfs_state = 2;
    plan_add_order(p, n);
}

static const char *stale_reason_text(int reason) {
    switch (reason) {
    case SW_VERSION: return "unknown interface version";
    case SW_MISSING: return "missing";
    case SW_SRC: return "source changed";
    case SW_IMPORT: return "imported interface changed";
    case SW_CFG: return "configuration changed";
    case SW_EMBED: return "embedded file changed";
    case SW_INCLUDE: return "include resolves differently";
    case SW_CINC: return "cinclude resolves differently";
    default: return "stale";
    }
}

static void evaluate_node(BuildPlan *p, PlanNode *n) {
    Sema *s = p->s;
    StaleWhy why;
    bool stale;
    size_t i;
    Arena *saved_arena = s->arena;
    Arena *tmp = NULL;
    const Sci *sci = n->sci;

    memset(&why, 0, sizeof why);
    if (sci == NULL && n->iface_path && fs_is_regular(n->iface_path)) {
        tmp = arena_new();
        s->arena = tmp;
        sci = iface_load_header(s, n->iface_path);
    }
    stale = sci_stale(s, n->mod, sci, &why);
    if (tmp) {
        s->arena = saved_arena;
        if (why.what)
            why.what = dup_arena(p->arena, why.what);
        arena_free(tmp);
    }
    if (!stale && n->mod && n->mod->rebuilt) {
        stale = true;
        why.reason = SW_SRC;
        why.what = NULL;
    }
    n->state = BUILD_UNIT_CURRENT;
    n->why_reason = SW_NONE;
    n->why_what = NULL;
    if (stale) {
        n->why_reason = why.reason;
        if (why.what)
            n->why_what = dup_arena(p->arena, why.what);
        if (!n->has_source) {
            if (why.reason == SW_CFG) {
                plan_error(p, E_406, (Pos){ 0, 0 },
                           "cannot rebuild unit '%s': its interface was built "
                           "under a different configuration and no source is available",
                           n->rel && *n->rel ? n->rel : n->src_path);
                n->state = BUILD_UNIT_UNREBUILDABLE;
            } else {
                plan_error(p, E_404, (Pos){ 0, 0 },
                           "cannot rebuild interface '%s' for '%s': source '%s' not found",
                           n->iface_path ? n->iface_path : "?",
                           n->rel && *n->rel ? n->rel : "?",
                           n->src_path ? n->src_path : "");
                n->state = BUILD_UNIT_UNREBUILDABLE;
            }
        } else if (s->opts.no_rebuild) {
            plan_error(p, E_404, (Pos){ 0, 0 },
                       "interface '%s' is stale (%s%s%s) and --no-rebuild was given",
                       n->iface_path ? n->iface_path : "?",
                       stale_reason_text(why.reason),
                       why.what ? ": " : "", why.what ? why.what : "");
            n->state = BUILD_UNIT_REBUILD;
        } else {
            n->state = BUILD_UNIT_REBUILD;
        }
    }

    /* --force rebuilds every unit with source regardless of.sci freshness. */
    if (p->s && p->s->opts.force && n->has_source && !n->skip &&
        n->state == BUILD_UNIT_CURRENT) {
        n->state = BUILD_UNIT_REBUILD;
    }

    /* Staleness propagates: a unit rebuilt because an import changed makes
       its own importers stale even before their imported interface hash
       changes on disk. */
    if (n->state == BUILD_UNIT_CURRENT) {
        for (i = 0; i < n->ndeps; i++) {
            PlanNode *d = n->deps[i];

            if (d->state != BUILD_UNIT_REBUILD)
                continue;
            n->propagated = true;
            n->why_reason = SW_IMPORT;
            n->why_what = d->rel ? dup_arena(p->arena, d->rel) : NULL;
            if (!n->has_source) {
                plan_error(p, E_406, (Pos){ 0, 0 },
                           "cannot rebuild unit '%s': imported unit '%s' changed "
                           "and no source is available",
                           n->rel && *n->rel ? n->rel : n->src_path,
                           d->rel ? d->rel : "?");
                n->state = BUILD_UNIT_UNREBUILDABLE;
            } else {
                n->state = BUILD_UNIT_REBUILD;
            }
            break;
        }
    }
}

static char *stem_of(const char *path) {
    const char *base = path ? strrchr(path, '/') : NULL;
    char *stem;
    char *dot;
    size_t n;

    base = base ? base + 1 : (path ? path : "");
    n = strlen(base);
    stem = xmalloc(n + 1);
    memcpy(stem, base, n + 1);
    dot = strrchr(stem, '.');
    if (dot && dot != stem)
        *dot = '\0';
    return stem;
}

/* "<dirname>_<stem>", with every non-alphanumeric character replaced so the
   result is usable as a file name component. */
static char *name_with_dir(const char *path, const char *stem) {
    const char *base = path ? strrchr(path, '/') : NULL;
    const char *start;
    size_t dn, i;
    Sb b;
    char *out;

    if (!base || base == path)
        return NULL;
    start = base;
    while (start > path && start[-1] != '/')
        start--;
    dn = (size_t)(base - start);
    sb_init(&b);
    for (i = 0; i < dn; i++) {
        unsigned char c = (unsigned char)start[i];

        sb_putc(&b, (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
                       (c >= 'A' && c <= 'Z') ? (char)c : '_');
    }
    sb_putc(&b, '_');
    sb_puts(&b, stem);
    out = xmalloc(sb_len(&b) + 1);
    memcpy(out, sb_str(&b), sb_len(&b) + 1);
    sb_free(&b);
    return out;
}

static bool name_taken(char **used, size_t n, const char *name) {
    size_t i;

    for (i = 0; i < n; i++)
        if (used[i] && strcmp(used[i], name) == 0)
            return true;
    return false;
}

/* Assign a unique output stem to every node; the root keeps its plain stem
   when it is free, as single-unit builds expect. */
static void assign_names(BuildPlan *p) {
    PlanNode **seq;
    char **used;
    size_t nu = 0, ns = 0, i;

    if (!p->norder)
        return;
    seq = xmalloc(p->norder * sizeof *seq);
    used = xcalloc(p->norder, sizeof *used);
    /* The root is the last unit in dependency order; give it first pick. */
    seq[ns++] = p->order[p->norder - 1];
    for (i = 0; i + 1 < p->norder; i++)
        seq[ns++] = p->order[i];

    for (i = 0; i < ns; i++) {
        PlanNode *n = seq[i];
        const char *path = n->rel && *n->rel ? n->rel : n->src_path;
        char *stem = stem_of(path);
        char *chosen;
        char *alt;

        if (!name_taken(used, nu, stem)) {
            chosen = arena_strndup(p->arena, stem, strlen(stem));
            free(stem);
        } else {
            char *tmp = name_with_dir(path, stem);
            size_t cap;
            unsigned k;

            alt = tmp ? tmp : xmalloc(strlen(stem) + 1);
            if (!tmp)
                strcpy(alt, stem);
            cap = strlen(alt) + 24;
            chosen = xmalloc(cap);
            for (k = 1;; k++) {
                if (k == 1 && !name_taken(used, nu, alt))
                    snprintf(chosen, cap, "%s", alt);
                else
                    snprintf(chosen, cap, "%s_%u", alt, k == 1 ? 2u : k);
                if (!name_taken(used, nu, chosen))
                    break;
            }
            free(alt);
            free(stem);
            {
                char *copy = arena_strndup(p->arena, chosen, strlen(chosen));

                free(chosen);
                chosen = copy;
            }
        }
        n->name = chosen;
        used[nu++] = chosen;
    }
    free(used);
    free(seq);
}

BuildPlan *build_plan_new(Sema *s, const char *main_path) {
    BuildPlan *p;
    PlanNode *root = NULL;
    char *real = NULL;
    uint32_t i;

    if (!s || !main_path) {
        if (s)
            diag_add(s->diags, SEV_ERROR, E_404, (Pos){ 0, 0 },
                     "build: no input file");
        return NULL;
    }
    p = xcalloc(1, sizeof *p);
    p->s = s;
    p->arena = arena_new();

    if (fs_is_regular(main_path)) {
        real = fs_realpath(main_path);
        for (i = 0; s->mods && i < s->nmods; i++) {
            Module *m = s->mods[i];

            if (m && m->unit && m->real && ((real && strcmp(m->real, real) == 0) ||
                                           strcmp(m->real, main_path) == 0)) {
                root = node_for_source(p, m, (Pos){ 0, 0 });
                break;
            }
        }
        free(real);
    }
    if (!root) {
        HirUnit *u;

        if (!fs_is_regular(main_path)) {
            plan_error(p, E_404, (Pos){ 0, 0 }, "cannot read '%s'", main_path);
        } else {
            u = sema_load_main(s, main_path);
            if (!u || !u->mod)
                plan_error(p, E_404, (Pos){ 0, 0 }, "cannot read '%s'", main_path);
            else
                root = node_for_source(p, u->mod, (Pos){ 0, 0 });
        }
    }
    if (!root || p->failed) {
        build_plan_free(p);
        return NULL;
    }
    visit_node(p, root);
    if (p->failed) {
        build_plan_free(p);
        return NULL;
    }
    for (i = 0; i < p->norder; i++) {
        PlanNode *n = p->order[i];
        const HirUnit *hu = n->mod ? n->mod->unit : NULL;

        if (hu && (unit_is_compiler_provided(hu) || unit_in_std_dir(hu)))
            n->provided = true;
        if (n == root || !hu)
            continue;
        if (n->provided && !lv_unit_has_runtime_defs(hu))
            n->skip = true;
    }
    for (i = 0; i < p->norder; i++)
        evaluate_node(p, p->order[i]);
    if (p->failed) {
        build_plan_free(p);
        return NULL;
    }
    assign_names(p);
    /* Detach from Sema so callers can free the front-end Sema before running
       per-unit builds. */
    for (i = 0; i < p->norder; i++) {
        p->order[i]->mod = NULL;
        p->order[i]->sci = NULL;
    }
    p->s = NULL;
    return p;
}

/* A check-only plan over interfaces given directly to `link`: one node per
   `.crafti` path, named by its source spelling so a diagnostic names the unit. */
BuildPlan *build_plan_from_ifaces(const char *const *paths, size_t n) {
    BuildPlan *p;
    size_t i;

    p = xcalloc(1, sizeof *p);
    p->arena = arena_new();
    for (i = 0; i < n; i++) {
        const char *f = paths ? paths[i] : NULL;
        PlanNode *node;
        char *src, *stem;

        if (!f || !*f || plan_find(p, f))
            continue;
        node = plan_add_node(p, f);
        node->iface_path = dup_arena(p->arena, f);
        src = to_src_path(f);
        node->src_path = dup_arena(p->arena, src ? src : f);
        node->rel = dup_arena(p->arena, src ? src : f);
        free(src);
        stem = stem_of(node->rel);
        node->name = dup_arena(p->arena, stem);
        free(stem);
        node->has_source = false;
        node->state = BUILD_UNIT_CURRENT;
        node->dfs_state = 2;
        plan_add_order(p, node);
    }
    return p;
}

void build_plan_free(BuildPlan *p) {
    size_t i;

    if (!p)
        return;
    for (i = 0; i < p->ndisc; i++)
        free(p->discovered[i]->deps);
    free(p->discovered);
    free(p->order);
    arena_free(p->arena);
    free(p);
}

size_t build_plan_count(const BuildPlan *p) {
    return p ? p->norder : 0;
}

static const PlanNode *plan_at(const BuildPlan *p, size_t i) {
    if (!p || i >= p->norder)
        return NULL;
    return p->order[i];
}

const char *build_plan_source(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->src_path : NULL;
}

const char *build_plan_iface(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->iface_path : NULL;
}

const char *build_plan_rel(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->rel : NULL;
}

const char *build_plan_name(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->name : NULL;
}

int build_plan_state(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->state : BUILD_UNIT_UNREBUILDABLE;
}

bool build_plan_has_source(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->has_source : false;
}

size_t build_plan_ndeps(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->ndeps : 0;
}

long build_plan_dep(const BuildPlan *p, size_t i, size_t k) {
    const PlanNode *n = plan_at(p, i);
    PlanNode *d;
    size_t j;

    if (!n || k >= n->ndeps)
        return -1;
    d = n->deps[k];
    if (!d)
        return -1;
    for (j = 0; j < p->norder; j++)
        if (p->order[j] == d)
            return (long)j;
    return -1;
}

bool build_plan_skip(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->skip : false;
}

bool build_plan_provided(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->provided : false;
}

int build_plan_why(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->why_reason : 0;
}

const char *build_plan_why_what(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->why_what : NULL;
}

bool build_plan_propagated(const BuildPlan *p, size_t i) {
    const PlanNode *n = plan_at(p, i);

    return n ? n->propagated : false;
}
