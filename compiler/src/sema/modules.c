#include "modules.h"

#include <stdlib.h>
#include <string.h>

#include "fsutil.h"
#include "sema.h"
#include "interface.h"
#include "iface_sats.h"
#include "sci_doc.h"
#include "scope.h"
#include "resolve.h"
#include "iface_inline.h"
#include "syntax/parser.h"
#include "syntax/ast.h"
#include "base/strbuf.h"

static struct Module *module_by_real(Sema *s, const char *real) {
    for (uint32_t i = 0; i < s->nmods; i++)
        if (strcmp(s->mods[i]->real, real) == 0)
            return s->mods[i];
    return NULL;
}

/* True when `real` lives under the toolchain's std or prelude directory. */
bool mod_path_is_toolchain(Sema *s, const char *real) {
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
        /* No --std-dir: recognise the source checkout by its shape
           (…/compiler/std/x.craft or …/compiler/prelude/x.craft). A test fixture
           under tests/prelude is not a toolchain unit. */
        static const char *const marks[] = {
            "/std/", "/compiler/prelude/"
        };

        for (size_t i = 0; i < sizeof marks / sizeof marks[0]; i++) {
            const char *q = strstr(real, marks[i]);

            if (q && strchr(q + strlen(marks[i]), '/') == NULL) {
                hit = true;
                break;
            }
        }
    }
    free(dir);
    return hit;
}

/* Record one directory that was searched and did not hold the file. */
static void tried_add(Sema *s, ModSearch *out, const char *dir) {
    const char **grown = arena_alloc(s->arena, (out->ntried + 1) * sizeof *grown);

    if (out->ntried)
        memcpy(grown, out->tried, out->ntried * sizeof *grown);
    grown[out->ntried++] = dir;
    out->tried = grown;
}

/* Try one root: DIR joined with NAME, regular files only. */
static bool search_dir(Sema *s, const char *dir, const char *name, ModSearch *out) {
    char *joined, *real;

    if (!dir || !*dir)
        return false;
    joined = fs_join(dir, name);
    if (!fs_is_regular(joined)) {
        tried_add(s, out, dir);
        free(joined);
        return false;
    }
    real = fs_realpath(joined);
    out->path = arena_strndup(s->arena, joined, strlen(joined));
    out->real = real ? arena_strndup(s->arena, real, strlen(real)) : out->path;
    out->rel = name;
    free(joined);
    free(real);
    return true;
}

/* Build a canonical relative path from canonical absolute ROOT to REAL.
   Both are expected to be realpath-normalized. Components are compared as
   paths, not as text prefixes. */
static const char *canonical_rel(Sema *s, const char *real, const char *fallback) {
    const char *rp[512], *pp[512];
    size_t rl[512], pl[512];
    size_t nr = 0, np = 0, i, common = 0;
    char *root = NULL;
    Sb b;
    const char *out;

    if (!s || !real || !s->opts.root_dir || !*s->opts.root_dir)
        return fallback;
    if (mod_path_is_toolchain(s, real))
        return fallback;
    root = fs_realpath(s->opts.root_dir);
    if (!root)
        return fallback;
    {
        const char *p = root;
        while (*p) {
            while (*p == '/') p++;
            if (!*p) break;
            rp[nr] = p;
            while (*p && *p != '/') p++;
            rl[nr] = (size_t)(p - rp[nr]);
            if (nr < 511) nr++;
        }
    }
    {
        const char *p = real;
        while (*p) {
            while (*p == '/') p++;
            if (!*p) break;
            pp[np] = p;
            while (*p && *p != '/') p++;
            pl[np] = (size_t)(p - pp[np]);
            if (np < 511) np++;
        }
    }
    while (common < nr && common < np &&
           rl[common] == pl[common] &&
           strncmp(rp[common], pp[common], rl[common]) == 0)
        common++;
    sb_init(&b);
    for (i = common; i < nr; i++) {
        if (b.n) sb_putc(&b, '/');
        sb_puts(&b, "..");
    }
    for (i = common; i < np; i++) {
        if (b.n) sb_putc(&b, '/');
        sb_puts(&b, arena_strndup(s->arena, pp[i], pl[i]));
    }
    free(root);
    if (b.n == 0)
        sb_puts(&b, ".");
    out = arena_strndup(s->arena, sb_str(&b), b.n);
    sb_free(&b);
    return out;
}

/* The `std/NAME` spelling names a unit in the toolchain std directory: the
   prefix is not a subdirectory inside std_dir. The name as
   written still reaches the file and -I roots first, so a local or -I copy
   of `std/NAME` shadows the toolchain unit. */
static bool is_std_spelling(const char *name) {
    return name && strncmp(name, "std/", 4) == 0 && name[4] != 0;
}

/* The one search-root table of §3.3 (Q2, Q157): the importing unit's own
   directory for the quoted form, then every -I directory in command-line
   order, then the std directory. `include` and `cinclude` share it: a header
   this compiler cannot find through a root is reported as
   MOD_ROOT_CC (-1) and left to the C compiler (cinclude_translate). The
   same call re-resolves a recorded root kind and relative path in stale.c,
   so a record and its check can never disagree about the order. In the std
   root, `std/NAME` is joined to std_dir as NAME. */
int modules_search(Sema *s, const char *from_dir, const char *name, int form, ModSearch *out) {
    static const char *const root_name[] = { "file", "include", "std" };

    memset(out, 0, sizeof *out);
    out->root_kind = MOD_ROOT_CC;
    out->rel = name;
    if (!s || !name)
        return -1;
    if (form == 1 && from_dir && *from_dir && search_dir(s, from_dir, name, out)) {
        out->root_kind = MOD_ROOT_FILE;
        out->root = root_name[MOD_ROOT_FILE];
        out->rel = canonical_rel(s, out->real, out->rel);
        return 0;
    }
    for (uint32_t i = 0; i < s->opts.nincdirs; i++)
        if (search_dir(s, s->opts.incdirs ? s->opts.incdirs[i] : NULL, name, out)) {
            out->root_kind = MOD_ROOT_INCLUDE;
            out->root = root_name[MOD_ROOT_INCLUDE];
            out->rel = canonical_rel(s, out->real, out->rel);
            return 0;
        }
    if (search_dir(s, s->opts.std_dir,
                   is_std_spelling(name) ? name + 4 : name, out)) {
        out->root_kind = MOD_ROOT_STD;
        out->root = root_name[MOD_ROOT_STD];
        return 0;
    }
    return -1;
}

int modules_find(Sema *s, FileId from, const char *name, int form, bool is_c, Pos at, ModFind *out) {
    const char *src = srcmap_path(s->map, from);
    char *dir = src ? fs_dirname(src) : NULL;
    ModSearch ms;

    (void)is_c;
    memset(out, 0, sizeof *out);
    if (modules_search(s, dir, name, form, &ms) != 0) {
        DiagId id = diag_add(s->diags, SEV_ERROR, 200, at, "cannot find module '%s'", name);

        for (uint32_t i = 0; i < ms.ntried; i++)
            diag_note(s->diags, id, at, "searched %s", ms.tried[i]);
        free(dir);
        return -1;
    }
    free(dir);
    out->path = ms.path;
    out->real = ms.real;
    out->root = ms.root;
    out->rel = ms.rel;
    out->tried = ms.tried;
    out->ntried = ms.ntried;
    /* A toolchain unit stays compiler-provided however it was spelled. The
       std tree imports its own files by relative path (the meta fixtures do
       `include("../../std/meta.craft")`), and classifying by the search root
       made such a unit non-provided; rebuilding it from source then failed
       with E116 on every bodiless declaration. The real path is the
       authority. */
    out->sys = ms.root_kind == MOD_ROOT_STD || mod_path_is_toolchain(s, ms.real);
    return 0;
}

/* Process-local read-only cache for compiler-provided (prelude/std) source
   files so batch runs read prelude and std units from disk once. */
typedef struct SysSrcEntry {
    char *real;
    char *text;
    size_t len;
} SysSrcEntry;

static SysSrcEntry *g_sys_src;
static size_t g_nsys_src, g_capsys_src;
static bool g_sys_src_atexit;

static void sys_src_free_all(void) {
    for (size_t i = 0; i < g_nsys_src; i++) {
        free(g_sys_src[i].real);
        free(g_sys_src[i].text);
    }
    free(g_sys_src);
    g_sys_src = NULL;
    g_nsys_src = 0;
    g_capsys_src = 0;
}

static const char *sys_src_read(const char *real, size_t *out_len) {
    for (size_t i = 0; i < g_nsys_src; i++) {
        if (strcmp(g_sys_src[i].real, real) == 0) {
            *out_len = g_sys_src[i].len;
            return g_sys_src[i].text;
        }
    }
    {
        size_t len = 0;
        char *text = fs_read_all(real, &len);

        if (!text)
            return NULL;
        if (!g_sys_src_atexit) {
            atexit(sys_src_free_all);
            g_sys_src_atexit = true;
        }
        if (g_nsys_src == g_capsys_src) {
            g_capsys_src = g_capsys_src ? g_capsys_src * 2 : 16;
            g_sys_src = xrealloc(g_sys_src, g_capsys_src * sizeof *g_sys_src);
        }
        g_sys_src[g_nsys_src].real = xmalloc(strlen(real) + 1);
        strcpy(g_sys_src[g_nsys_src].real, real);
        g_sys_src[g_nsys_src].text = text;
        g_sys_src[g_nsys_src].len = len;
        g_nsys_src++;
        *out_len = len;
        return text;
    }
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
    m->provided = f->sys;                       /* only the toolchain copies are compiler-provided */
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
        char *owned = NULL;
        const char *text = NULL;
        ParseOpts po;

        if (f->sys)
            text = sys_src_read(m->real, &len);
        else
            text = owned = fs_read_all(m->real, &len);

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
        free(owned);
        m->loading = false;
        m->loaded = false;          /* parsed, not yet processed */
    }
    s->mods[s->nmods++] = m;
    return m;
}

/* Import one unit. The interface is the only thing read here: `ensure_current`
 * rebuilds the unit (from source, through the same pipeline and cycle check)
 * when its `.crafti` is missing or stale, and `exports_from_sci` turns the file
 * into the stubs the importer resolves against. Return codes follow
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
        exp = m ? m->exp : NULL;                 /* a C header has no the language interface */
    } else if (m && m->exp && m->exp_from_sci) {
        exp = m->exp;
    } else {
        char *ip;
        Sci *sci;
        int rc = ensure_current(s, m, at);

        if (rc)
            return rc;
        /* generics (MD-1): source declarations are the canonical names for the
           protocol and implementation tables. An interface that is current
           skips the rebuild in ensure_current, but its source was parsed by
           modules_load and resolving it here gives the imported unit its
           source items, so generics can collect them and `genh_canon_def` can map
           the interface stubs onto them. A module already processed by a
           rebuild is left alone. */
        if (m && m->unit && !m->loaded) {
            rc = unit_process(s, m->unit);
            if (rc)
                return rc;
            m->loaded = true;
        }
        {
            Arena *doc_arena = arena_new();

            if (m && m->mem_iface) {
                sci = sci_read_into(s, m->path, m->mem_iface, m->mem_iface_len, doc_arena);
            } else {
                ip = iface_path_for(s, m);
                sci = ip ? iface_load_into(s, ip, doc_arena) : NULL;
                free(ip);
            }
            if (!sci) {
                arena_free(doc_arena);
                sema_diag(s, SEV_ERROR, 404, at, 0, "cannot read interface for '%s'",
                          m && m->path ? m->path : "?");
                return 2;
            }
            /* A relative import can land on the toolchain's std copy; its
               interface records whether it is compiler-provided, and the
               intrinsic stubs must keep that flag for binding. */
            if (sci->provided) {
                m->provided = true;
                m->in_std = true;
                /* Def references in the interface use the unit's rel at write
                   time; keep it so they resolve when the same file is reached
                   through a different search root. */
                if (sci->unit_rel)
                    m->rel = arena_strndup(s->arena, sci->unit_rel,
                                           strlen(sci->unit_rel));
                if (m->unit)
                    m->unit->provided = true;
            }
            exp = exports_from_sci(s, m, sci);
            if (m)
                m->exp = exp;
            /* bodies read from the unit's `@inline` section were queued
               by `sci_read` (it gets no Module); now that `exports_from_sci` has
               built the stubs, link them onto `as.fn.body` before the importing
               unit is resolved or checked. */
            (void)iface_inline_attach(s, m);
            /* the imported unit's implementations enter the table with
               `imported = true` before the importing unit's own coherence check. */
            (void)iface_sats_attach(s, m);
            if (m)
                m->exp_from_sci = true;
            arena_free(doc_arena);
        }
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

/* `file` reports the unit's path relative to its search root (Q153, open
   question 19): the root of the file holding the outermost run-time call.
   A module found through the search table already carries that relative path
   in `m->rel`; the main file given on the command line has no search root
   other than its own directory, so its reported path is its name and never
   the (possibly absolute) command-line spelling. */
const char *modules_file_path(Sema *s, const Module *m) {
    const char *p, *slash;

    if (!m)
        return "";
    p = m->rel && m->rel[0] ? m->rel : (m->path ? m->path : "");
    if (!p[0])
        return "";
    if (s && m->unit && s->nunits > 0 && s->units[0] == m->unit) {
        slash = strrchr(p, '/');
        return slash ? slash + 1 : p;
    }
    return p;
}

/* The same for a source file id. A file no module owns (a virtual file a
   macro created) still reports a name, never an absolute path. */
const char *modules_file_path_of(Sema *s, FileId f) {
    const char *p, *slash;

    if (!s)
        return "";
    for (uint32_t i = 0; i < s->nmods; i++) {
        Module *m = s->mods[i];

        if (m && m->unit && m->unit->file == f)
            return modules_file_path(s, m);
    }
    p = srcmap_path(s->map, f);
    if (!p)
        return "";
    slash = strrchr(p, '/');
    return slash ? slash + 1 : p;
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
