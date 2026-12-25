#include "sema.h"
#include "cache.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "ct/hyg.h"
#include "fsutil.h"
#include "syntax/ast.h"
#include "modules.h"
#include "sema/tc.h"
#include "syntax/parser.h"

static const SemaOpts default_opts = { .fuel = 1000000, .embed_max = 16u << 20 };

Ast *sema_ast(Sema *s) { return s->ast; }

Sema *sema_new(const SemaOpts *o) {
    Sema *s = xcalloc(1, sizeof *s);

    s->opts = o ? *o : default_opts;
    if (!s->opts.fuel)
        s->opts.fuel = 1000000;
    if (!s->opts.embed_max)
        s->opts.embed_max = 16u << 20;
    s->arena = arena_new();
    s->in = intern_new();
    s->map = srcmap_new();
    s->diags = diags_new(s->map);
    s->ast = ast_new(s->arena, s->in, s->map, s->diags);
    for (uint32_t i = 0; i < s->opts.nplugins; i++)
        if (s->opts.plugins[i].install)
            s->opts.plugins[i].install(s);
    return s;
}

void sema_set_hooks(Sema *s, const SemaHooks *h) {
    if (!h)
        return;
    if (h->eval_when)
        s->hooks.eval_when = h->eval_when;
    if (h->expand)
        s->hooks.expand = h->expand;
    if (h->eval_const)
        s->hooks.eval_const = h->eval_const;
    if (h->eval_len)
        s->hooks.eval_len = h->eval_len;
    if (h->item_type)
        s->hooks.item_type = h->item_type;
    if (h->expr_width)
        s->hooks.expr_width = h->expr_width;
    if (h->dump_hir)
        s->hooks.dump_hir = h->dump_hir;
    if (h->free_sema)
        s->hooks.free_sema = h->free_sema;
}

void sema_free(Sema *s) {
    if (!s)
        return;
    if (s->hooks.free_sema)
        s->hooks.free_sema(s);
    iface_cache_cleanup(s);
    /* s->seen and its message text are arena-owned (sema_diag). */
    free(s->hyg);
    free(s->mods);
    free(s->units);
    ast_free(s->ast);
    diags_free(s->diags);
    tc_release_sema(s);
    srcmap_free(s->map);
    intern_free(s->in);
    arena_free(s->arena);
    free(s);
}

void sema_diag(Sema *s, Severity sev, unsigned code, Pos at, uint32_t hyg, const char *fmt, ...) {
    va_list ap;
    char *msg;
    int len;
    DiagId id;

    va_start(ap, fmt);
    {
        va_list cp;

        va_copy(cp, ap);
        len = vsnprintf(NULL, 0, fmt, cp);
        va_end(cp);
    }
    if (len < 0)
        len = 0;
    /* Arena-owned: the table below keeps the text for the whole compilation,
       and every Sema owner already frees the arena. */
    msg = arena_alloc(s->arena, (size_t)len + 1);
    msg[0] = 0;
    vsnprintf(msg, (size_t)len + 1, fmt, ap);
    va_end(ap);

    /* The same syntax can reach here once per path that resolves it (see
       Sema.seen). Report it once; an exact repeat carries no new
       information, and sema_note_chain would repeat the notes too. */
    for (uint32_t i = 0; i < s->nseen; i++)
        if (s->seen[i].code == code && s->seen[i].file == at.file &&
            s->seen[i].off == at.off &&
            strcmp(s->seen[i].msg, msg) == 0)
            return;
    if (s->nseen == s->capseen) {
        uint32_t cap = s->capseen ? s->capseen * 2 : 32;
        struct SemaSeenDiag *v = arena_alloc(s->arena, cap * sizeof *v);

        if (s->nseen)
            memcpy(v, s->seen, s->nseen * sizeof *v);
        s->seen = v;
        s->capseen = cap;
    }
    s->seen[s->nseen].code = code;
    s->seen[s->nseen].file = at.file;
    s->seen[s->nseen].off = at.off;
    s->seen[s->nseen].msg = msg;
    s->nseen++;

    id = diag_add(s->diags, sev, code, at, "%s", msg);
    sema_note_chain(s, id, hyg);
}

void sema_note_chain(Sema *s, DiagId id, uint32_t hyg) {
    const HygEntry *e;
    OriginId org;
    uint32_t frames = 0;

    if (hyg == 0 || id == DIAG_NONE)
        return;
    e = hyg_get(s, hyg);
    org = e ? e->org : 0;
    /* Walk the whole expansion chain rather than only its root: a macro called
       by a macro called by the user reads user -> macro1 -> macro2, each frame
       at its own call site. The bound guards a malformed origin graph, it is
       not a limit on legitimate nesting. */
    while (org != 0 && frames < 64) {
        const Origin *o = ast_origin(s->ast, org);

        if (!o)
            break;
        diag_note(s->diags, id, (Pos){ o->call.file, o->call.lo },
                  "in expansion of '%s'", intern_str(s->in, o->macro, NULL));
        frames++;
        org = o->parent;
    }
    /* A stamp with no origin graph keeps the single positional note. */
    if (frames == 0 && e)
        diag_note(s->diags, id, e->root_pos, "expanded from here");
}

HirUnit *sema_load_main(Sema *s, const char *path) {
    size_t len = 0;
    char *text = fs_read_all(path, &len);
    FileId f;
    ParseOpts po;
    Node *file;
    HirUnit *u;

    if (!text)
        return NULL;                       /* the driver reports the I/O error */
    if (!s->opts.root_dir || !*s->opts.root_dir) {
        char *real = fs_realpath(path);

        if (real) {
            char *d = fs_dirname(real);

            if (d) {
                s->opts.root_dir = arena_strndup(s->arena, d, strlen(d));
                free(d);
            }
            free(real);
        }
    }
    f = srcmap_add(s->map, path, text, len);
    free(text);
    memset(&po, 0, sizeof po);
    {
        char *real0 = fs_realpath(path);
        const char *rp = real0 ? real0 : path;

        po.compiler_unit = mod_path_is_toolchain(s, rp);
        free(real0);
    }
    file = (Node *)parse_file(s->ast, f, &po);
    u = arena_alloc(s->arena, sizeof *u);
    memset(u, 0, sizeof *u);
    u->file = f;
    u->ast = file;
    u->test_mode = s->opts.test_mode;
    {
        struct Module *m = arena_alloc(s->arena, sizeof *m);
        char *real = fs_realpath(path);

        memset(m, 0, sizeof *m);
        m->path = arena_strndup(s->arena, path, strlen(path));
        m->real = real ? arena_strndup(s->arena, real, strlen(real)) : m->path;
        m->provided = mod_path_is_toolchain(s, m->real);
        m->in_std = m->provided;
        m->root = "file";
        /* display path: relative to the working directory when possible, so
           interfaces are deterministic across build directories */
        {
            char *cwd = getcwd(NULL, 0);
            size_t n = cwd ? strlen(cwd) : 0;

            if (m->provided) {
                const char *base = strrchr(m->real, '/');

                base = base ? base + 1 : m->real;
                m->rel = arena_strndup(s->arena, base, strlen(base));
            } else if (cwd && path[0] == '/' && strncmp(path, cwd, n) == 0 && path[n] == '/')
                m->rel = arena_strndup(s->arena, path + n + 1, strlen(path + n + 1));
            else if (path[0] == '/')
                m->rel = arena_strndup(s->arena, path + 1, strlen(path + 1));
            else
                m->rel = m->path;
            free(cwd);
        }
        m->unit = u;
        m->loaded = true;
        free(real);
        u->mod = m;
        u->provided = m->provided;
        if (s->nmods == s->capmods) {
            uint32_t cap = s->capmods ? s->capmods * 2 : 8;
            struct Module **v = xrealloc(s->mods, cap * sizeof *v);

            s->mods = v;
            s->capmods = cap;
        }
        s->mods[s->nmods++] = m;
    }
    if (s->nunits == s->capunits) {
        uint32_t cap = s->capunits ? s->capunits * 2 : 8;
        HirUnit **v = xrealloc(s->units, cap * sizeof *v);

        s->units = v;
        s->capunits = cap;
    }
    s->units[s->nunits++] = u;
    return u;
}
