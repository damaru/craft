#include "modules.h"

#include <stdlib.h>
#include <string.h>

#include "fsutil.h"
#include "sema.h"
#include "interface.h"
#include "sci_doc.h"
#include "scope.h"
#include "syntax/parser.h"
#include "syntax/ast.h"

static struct Module *module_by_real(Sema *s, const char *real) {
    for (uint32_t i = 0; i < s->nmods; i++)
        if (strcmp(s->mods[i]->real, real) == 0)
            return s->mods[i];
    return NULL;
}

/* True when `real` lives under the toolchain's std or prelude directory. */
static bool mod_path_is_toolchain(Sema *s, const char *real) {
    static const char *const tails[] = { "/std", "/prelude", NULL };
    char *dir = NULL;
    bool hit = false;

    if (!real)
        return false;
    if (s->opts.std_dir && s->opts.std_dir[0]) {
        dir = fs_realpath(s->opts.std_dir);
        if (dir && strncmp(real, dir, strlen(dir)) == 0 &&
            (real[strlen(dir)] == '/' || real[strlen(dir)] == 0))
            hit = true;
    }
    if (!hit) {
        /* No --std-dir: recognise the tree by its shape (…/compiler/std/x.sc). */
        for (size_t i = 0; tails[i]; i++) {
            size_t tl = strlen(tails[i]);
            size_t rl = strlen(real);

            if (rl > tl + 1 && strcmp(real + rl - tl, tails[i]) != 0) {
                const char *slash = strrchr(real, '/');

                if (!slash)
                    continue;
                {
                    size_t dl = (size_t)(slash - real);

                    if (dl > tl && strncmp(real + dl - tl, tails[i], tl) == 0) {
                        hit = true;
                        break;
                    }
                }
            }
        }
    }
    free(dir);
    return hit;
}

static int try_dir(Sema *s, const char *dir, const char *name, int form, bool is_c,
                   const char *root, ModFind *out, const char ***tried, uint32_t *ntried, Pos at) {
    (void)s;
    char *joined = fs_join(dir, name);
    char *real;
    bool ok;

    (void)form;
    (void)at;
    if (fs_is_regular(joined)) {
        real = fs_realpath(joined);
        if (!real) {
            free(joined);
            return -1;
        }
        out->path = arena_strndup(s->arena, joined, strlen(joined));
        out->real = arena_strndup(s->arena, real, strlen(real));
        out->root = root;
        out->rel = name;
        /* A toolchain unit stays compiler-provided however it was spelled.  The
           std tree imports its own files by relative path (the meta fixtures do
           `include("../../std/meta.sc")`), and classifying by the search root
           made such a unit non-provided; rebuilding it from source then failed
           with E116 on every bodiless declaration.  The real path is the
           authority. */
        out->sys = strcmp(root, "std") == 0 || mod_path_is_toolchain(s, real);
        free(joined);
        free(real);
        return 0;
    }
    free(joined);
    ok = false;
    (void)ok;
    (void)is_c;
    {
        const char **grown = arena_alloc(s->arena, (*ntried + 1) * sizeof *grown);

        if (*ntried)
            memcpy(grown, *tried, *ntried * sizeof *grown);
        grown[(*ntried)++] = dir;
        *tried = grown;
    }
    return -1;
}

int modules_find(Sema *s, FileId from, const char *name, int form, bool is_c, Pos at, ModFind *out) {
    const char **tried = NULL;
    uint32_t ntried = 0;
    const char *src = srcmap_path(s->map, from);
    char *dir = src ? fs_dirname(src) : NULL;
    int rc = -1;

    memset(out, 0, sizeof *out);
    if (form == 1 && dir)
        rc = try_dir(s, dir, name, form, is_c, "file", out, &tried, &ntried, at);
    for (uint32_t i = 0; rc != 0 && i < s->opts.nincdirs; i++)
        rc = try_dir(s, s->opts.incdirs[i], name, form, is_c, "include", out, &tried, &ntried, at);
    if (rc != 0 && s->opts.std_dir)
        rc = try_dir(s, s->opts.std_dir, name, form, is_c, "std", out, &tried, &ntried, at);
    if (rc != 0) {
        DiagId id = diag_add(s->diags, SEV_ERROR, 200, at, "cannot find module '%s'", name);

        for (uint32_t i = 0; i < ntried; i++)
            diag_note(s->diags, id, at, "searched %s", tried[i]);
        if (dir)
            free(dir);
        return -1;
    }
    if (dir)
        free(dir);
    out->tried = tried;
    out->ntried = ntried;
    return 0;
}

Module *modules_load(Sema *s, const ModFind *f, Pos at) {
    struct Module *m = module_by_real(s, f->real);

    if (m)
        return m;
    m = arena_alloc(s->arena, sizeof *m);
    memset(m, 0, sizeof *m);
    m->path = f->path;
    m->real = f->real;
    m->root = f->root;
    m->rel = f->rel;
    m->in_std = f->sys;
    m->provided = f->sys;                       /* only the toolchain copies are compiler-provided (R2-3) */
    m->is_c = false;
    m->loading = true;
    if (s->nmods == s->capmods) {
        uint32_t cap = s->capmods ? s->capmods * 2 : 8;
        struct Module **v = xrealloc(s->mods, cap * sizeof *v);

        s->mods = v;
        s->capmods = cap;
    }
    {
        size_t len = 0;
        char *text = fs_read_all(m->real, &len);
        ParseOpts po;

        if (!text) {
            sema_diag(s, SEV_ERROR, 404, at, 0, "cannot read '%s'", m->path);
            m->loading = false;
            m->loaded = false;
            return m;
        }
        memset(&po, 0, sizeof po);
        po.compiler_unit = m->provided;
        m->unit = arena_alloc(s->arena, sizeof *m->unit);
        memset(m->unit, 0, sizeof *m->unit);
        m->unit->mod = m;
        m->unit->file = srcmap_add(s->map, m->path, text, len);
        m->unit->ast = (Node *)parse_file(s->ast, m->unit->file, &po);
        m->unit->scope = scope_new(s, NULL, 1);
        m->unit->provided = m->provided;
        free(text);
        m->loading = false;
        m->loaded = false;          /* parsed, not yet processed */
    }
    s->mods[s->nmods++] = m;
    return m;
}

/* Import one unit.  The interface is the only thing read here: `ensure_current`
 * rebuilds the unit (from source, through the same pipeline and cycle check)
 * when its `.sci` is missing or stale, and `exports_from_sci` turns the file
 * into the stubs the importer resolves against.  Return codes follow
 * `build_order.c`: 0 ok, 1 a diagnostic was reported, 2 an input error. */
int modules_import(Sema *s, HirUnit *u, Module *m, Sym alias, bool cinc, Pos at) {
    struct ImportRec *r;
    Exports *exp;

    for (uint32_t i = 0; i < u->nimports; i++) {
        struct ImportRec *e = &u->imports[i];

        if (e->mod == m && e->alias == alias)
            return 0;                            /* repeated import in one unit: no-op */
    }

    if (cinc) {
        exp = m ? m->exp : NULL;                 /* a C header has no SafeC interface */
    } else {
        char *ip;
        Sci *sci;
        int rc = ensure_current(s, m, at);

        if (rc)
            return rc;
        ip = iface_path_for(s, m);
        sci = ip ? iface_load(s, ip) : NULL;
        free(ip);
        if (!sci) {
            sema_diag(s, SEV_ERROR, 404, at, 0, "cannot read interface for '%s'",
                      m && m->path ? m->path : "?");
            return 2;
        }
        /* A relative import can land on the toolchain's std copy; its
           interface records whether it is compiler-provided, and the
           intrinsic stubs must keep that flag for binding (R2-3). */
        if (sci->provided) {
            m->provided = true;
            m->in_std = true;
            /* Def references in the interface use the unit's rel at write
               time; keep it so they resolve when the same file is reached
               through a different search root. */
            if (sci->unit_rel)
                m->rel = sci->unit_rel;
            if (m->unit)
                m->unit->provided = true;
        }
        exp = exports_from_sci(s, m, sci);
    }

    r = arena_alloc(s->arena, sizeof *r);
    r->mod = m;
    r->alias = alias;
    r->cinc = cinc;
    r->pos = at;

    if (u->nimports == 0) {
        u->imports = arena_alloc(s->arena, sizeof *u->imports);
        u->nimports = 0;
    } else {
        struct ImportRec *grown = arena_alloc(s->arena, (u->nimports + 1) * sizeof *grown);

        memcpy(grown, u->imports, u->nimports * sizeof *grown);
        u->imports = grown;
    }
    u->imports[u->nimports++] = *r;

    if (alias && u->scope) {
        HirDef *d = hdef_new(s, DK_MODULE, alias, at, u);

        d->as.mod.mod = m;
        d->as.mod.exp = exp;
        if (scope_declare(u->scope, d))
            sema_diag(s, SEV_ERROR, 201, at, 0, "'%s' is already declared",
                      intern_str(s->in, alias, NULL));
    }
    return 0;
}

bool unit_is_compiler_provided(const HirUnit *u) {
    return u && u->mod && u->mod->provided;
}

bool unit_in_std_dir(const HirUnit *u) {
    return u && u->mod && u->mod->in_std;
}

bool unit_imports(const HirUnit *from, const HirUnit *to) {
    if (!from || !to)
        return false;
    for (uint32_t i = 0; i < from->nimports; i++)
        if (from->imports[i].mod && from->imports[i].mod->unit == to)
            return true;
    return false;
}

HirUnit *hir_item_unit(const HirDef *d) {
    return d ? d->unit : NULL;
}
