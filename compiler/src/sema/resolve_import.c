#include "resolve.h"

#include <stdlib.h>
#include <string.h>

#include "modules.h"
#include "prelude.h"
#include "sema.h"
#include "ast_view.h"
#include "cinclude.h"
#include "fsutil.h"
#include "scope.h"
#include "interface.h"
#include "srcmap.h"
#include "ct/ct.h"

/* `cinclude` is resolved from the compiler-provided C99 table, never from a
   rebuilt interface: prelude/c99.sc is a provided unit, its declarations are
   deliberately non-pub, and FILE lives in its unit scope (an extern block),
   so the exporter is built from the in-process module.  Each declaration
   carries the header C99 declares it in as a trailing `// header: <file>`
   comment; that comment is the only link between a name and its header
   (plan requirement 5b, Q73). */

static Module *c99_module(Sema *s) {
    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->rel && strcmp(s->mods[i]->rel, "c99.sc") == 0 &&
            s->mods[i]->provided)
            return s->mods[i];
    return NULL;
}

/* The header named by a declaration's own line, "stdio.h" for either
   `// header: <stdio.h>` or `// header: "stdio.h"`.  Empty when the line
   carries no such comment. */
static void def_header(Sema *s, const HirUnit *u, const HirDef *d,
                       char *out, size_t cap) {
    const char *txt;
    size_t len = 0;
    uint32_t b, e, i;

    out[0] = 0;
    if (!s || !u || !d || d->pos.file != u->file)
        return;
    txt = srcmap_text(s->map, d->pos.file, &len);
    if (!txt || d->pos.off > len)
        return;
    b = d->pos.off;
    while (b > 0 && txt[b - 1] != '\n')
        b--;
    e = d->pos.off;
    while (e < len && txt[e] != '\n')
        e++;
    for (i = b; i + 10 <= e; i++) {
        uint32_t k = 0;

        if (memcmp(txt + i, "// header:", 10) != 0)
            continue;
        i += 10;
        while (i < e && (txt[i] == ' ' || txt[i] == '\t'))
            i++;
        if (i < e && (txt[i] == '<' || txt[i] == '"')) {
            char close = txt[i] == '<' ? '>' : '"';

            i++;
            while (i < e && txt[i] != close && k + 1 < cap)
                out[k++] = txt[i++];
        } else {
            while (i < e && txt[i] != ' ' && txt[i] != '\t' && k + 1 < cap)
                out[k++] = txt[i++];
        }
        out[k] = 0;
        return;
    }
}

static Exports *cinclude_exports(Sema *s, const char *header) {
    Exports *exp = arena_alloc(s->arena, sizeof *exp);
    Module *c99 = c99_module(s);

    memset(exp, 0, sizeof *exp);
    exp->pub = scope_new(s, NULL, 1);
    exp->defscope = scope_new(s, NULL, 1);
    if (!c99 || !c99->unit || !c99->unit->scope)
        return exp;
    for (uint32_t i = 0; i < c99->unit->scope->n; i++) {
        HirDef *d = c99->unit->scope->v[i];
        char hdr[128];

        if (!d || !d->name)
            continue;
        def_header(s, c99->unit, d, hdr, sizeof hdr);
        if (hdr[0] && strcmp(hdr, header) == 0)
            scope_declare(exp->pub, d);
    }
    return exp;
}

/* A synthetic Module stands in for one C header: it has an interface but no
   SafeC unit, so `modules_import` records the qualifier and the ImportRec
   without ever loading or rebuilding anything. */
static Module *cinclude_module(Sema *s, const char *header) {
    Module *m;

    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->root && strcmp(s->mods[i]->root, "cinclude") == 0 &&
            s->mods[i]->rel && strcmp(s->mods[i]->rel, header) == 0)
            return s->mods[i];
    m = arena_alloc(s->arena, sizeof *m);
    memset(m, 0, sizeof *m);
    m->name = intern(s->in, header, strlen(header));
    m->path = header;
    m->real = header;
    m->root = "cinclude";
    m->rel = header;
    m->is_c = true;
    m->loaded = true;
    m->exp = cinclude_exports(s, header);
    if (s->nmods == s->capmods) {
        uint32_t cap = s->capmods ? s->capmods * 2 : 8;

        s->mods = xrealloc(s->mods, cap * sizeof *s->mods);
        s->capmods = cap;
    }
    s->mods[s->nmods++] = m;
    return m;
}

/* Where a `cinclude` header was found, in the same four terms `stale.c`
   checks: 0 the unit's directory, 1 an `-I` directory, 2 the std directory,
   and -1 "not a SafeC search root" — the header is a system one that only the
   C compiler resolves.

   The record used to claim `root_kind = 0` and `sha = ""` unconditionally, so
   `cincs_stale` compared a file in the unit's directory against an empty hash
   and *every* unit with a `cinclude` was stale for ever (SW_CINC, E404 under
   --no-rebuild).  A header this compiler can see is now recorded with its
   real root, relative path and content hash (so changing it invalidates the
   interface); one it cannot see is recorded honestly as root -1 and left to
   the configuration hash, whose `cc` key already carries the C compiler's
   identity and predefined-macro hash. */
static int cinc_root(Sema *s, HirUnit *u, const char *header, bool quoted,
                     const char **rel, char sha[65]) {
    const char *src = u && s->map ? srcmap_path(s->map, u->file) : NULL;
    char *dir = NULL;

    for (int root = 0; root < 3; root++) {
        char *p;
        char *buf;
        size_t n = 0;

        if (root == 0) {
            if (!quoted || !src)
                continue;
            dir = fs_dirname(src);
            p = fs_join(dir, header);
            free(dir);
        } else if (root == 1) {
            p = NULL;
            for (uint32_t i = 0; p == NULL && i < s->opts.nincdirs; i++)
                if (s->opts.incdirs[i]) {
                    char *q = fs_join(s->opts.incdirs[i], header);

                    if (fs_is_regular(q))
                        p = q;
                    else
                        free(q);
                }
            if (!p)
                continue;
        } else {
            if (!s->opts.std_dir)
                continue;
            p = fs_join(s->opts.std_dir, header);
        }
        if (!p || !fs_is_regular(p)) {
            free(p);
            continue;
        }
        buf = fs_read_all(p, &n);
        free(p);
        if (!buf)
            continue;
        fs_sha256_hex(buf, n, sha);
        free(buf);
        *rel = header;
        return root;
    }
    sha[0] = 0;
    *rel = header;
    return -1;
}

static void record_cinclude(Sema *s, HirUnit *u, const char *header, bool quoted) {
    CincRec *grown = arena_alloc(s->arena, (u->ncincs + 1) * sizeof *grown);
    CincRec *r;
    const char *rel = header;

    if (u->ncincs)
        memcpy(grown, u->cincs, u->ncincs * sizeof *grown);
    u->cincs = grown;
    r = &grown[u->ncincs++];
    memset(r, 0, sizeof *r);
    r->name = header;
    r->quoted = quoted;
    r->root_kind = cinc_root(s, u, header, quoted, &rel, r->sha);
    r->rel = rel;
}

static int resolve_cinclude(Sema *s, HirUnit *u, const char *header,
                            bool quoted, Sym alias, Pos at) {
    Module *m;

    record_cinclude(s, u, header, quoted);
    m = cinclude_module(s, header);
    return modules_import(s, u, m, alias, true, at);
}
/* A cycle is reported with the names the user wrote, not the search path:
   `a.sc -> b.sc -> a.sc` (Requirement 8). */
static const char *cycle_name(const Module *m) {
    const char *p = m && m->rel ? m->rel : (m && m->path ? m->path : "?");
    const char *slash = strrchr(p, '/');

    return slash ? slash + 1 : p;
}

/* A top-level `const` item of this unit named `name`, if any.  Imports are
   resolved before the unit's items are built, so a computed path builds the
   const declaration from its AST here. */
static const Node *const_named(HirUnit *u, Sym name) {
    if (!u || !u->ast)
        return NULL;
    for (uint32_t i = 0; i < u->ast->list.n; i++) {
        const Node *it = u->ast->list.v[i];

        if (it && it->kind == NK_CONST && it->name == name)
            return it;
    }
    return NULL;
}

/* §3.3: evaluate a computed `str` include argument.  Returns 1 when the name
   is a const and its value is a str, 2 when it is a const but the evaluation
   or the value kind failed (a diagnostic is already emitted), and 0 when the
   name does not denote a const at all. */
static int eval_computed_path(Sema *s, HirUnit *u, const Node *path, bool is_c,
                              const char **out) {
    const Node *item = const_named(u, path->name);
    HirDef *cd;
    const struct CtVal *v = NULL;
    const char *p = NULL;
    size_t pn = 0;

    if (!item || !path->name)
        return 0;
    cd = hir_item(s, u->scope, item);
    if (!cd || !s->hooks.eval_const || s->hooks.eval_const(s, cd, &v) != 0)
        return 2;                   /* the evaluator reported the failure */
    if (v && (v->k == CV_STR || v->k == CV_BYTES)) {
        p = v->as.s.p;
        pn = v->as.s.n;
    } else if (v && (v->k == CV_SLICE || v->k == CV_ARRAY)) {
        char *buf = arena_alloc(s->arena, v->as.arr.n + 1);
        bool bytes = true;

        for (size_t i = 0; i < v->as.arr.n; i++) {
            const struct CtVal *el = &v->as.arr.v[i];

            if (!el || el->k != CV_INT || el->bits != 8 || el->sgn ||
                el->as.u > 255) {
                bytes = false;
                break;
            }
            buf[i] = (char)el->as.u;
        }
        if (bytes) {
            buf[v->as.arr.n] = 0;
            p = buf;
            pn = v->as.arr.n;
        }
    }
    if (!p) {
        sema_diag(s, SEV_ERROR, 308, node_pos(path), 0,
                  "the argument of '%s' must be a str",
                  is_c ? "cinclude" : "include");
        return 2;
    }
    *out = arena_strndup(s->arena, p, pn);
    return 1;
}

/* Resolve one `include`/`cinclude` import item: find, load, register the
 * qualifier, and process the imported unit (recursively, cycle-checked). */
int resolve_import(Sema *s, HirUnit *u, const Node *n) {
    const char *text = NULL;
    bool quoted = false;
    bool is_c = n->aux == IMP_CINCLUDE;
    const Node *path = n->a;
    ModFind f;
    Module *m;

    if (!path)
        return 1;
    if (path->kind == NK_STRING) {
        text = intern_str(s->in, path->name, NULL);
        quoted = true;
    } else if (path->kind == NK_BARE_PATH) {
        /* `include(P)` is a bare path syntactically.  A unit const of that
           name is the computed form §3.3 describes; anything else stays a
           literal path (`include(std/vec.sc)`). */
        int k = eval_computed_path(s, u, path, is_c, &text);

        if (k == 2)
            return 1;
        if (k == 1)
            quoted = true;          /* a computed path is a project path */
        else
            text = intern_str(s->in, path->name, NULL);
    } else {
        int k = eval_computed_path(s, u, path, is_c, &text);

        if (k == 2)
            return 1;
        if (k == 0) {
            sema_diag(s, SEV_ERROR, 200, node_pos(path), 0,
                      "unresolved name '%s'", intern_str(s->in, path->name, NULL));
            return 1;
        }
        quoted = true;
    }
    if (is_c)
        return resolve_cinclude(s, u, text, quoted, n->name, node_pos(path));
    if (modules_find(s, u->file, text, quoted ? 1 : 0, false, node_pos(path), &f) != 0)
        return 1;
    m = modules_load(s, &f, node_pos(path));
    if (!m)
        return 1;
    if (m->unit == u) {
        sema_diag(s, SEV_ERROR, 202, node_pos(path), 0, "a unit cannot import itself");
        return 1;
    }
    if (m->loading) {
        char chain[512];
        size_t off = 0;
        uint32_t start = s->nunit_stack;

        for (uint32_t i = 0; i < s->nunit_stack; i++)
            if (s->unit_stack[i] == m) {
                start = i;
                break;
            }
        off += (size_t)snprintf(chain + off, sizeof chain - off, "import cycle: %s",
                                cycle_name(m));
        for (uint32_t i = start; i < s->nunit_stack && off < sizeof chain; i++)
            off += (size_t)snprintf(chain + off, sizeof chain - off, " -> %s",
                                    cycle_name(s->unit_stack[i]));
        if (off < sizeof chain &&
            (s->nunit_stack == 0 ||
             s->unit_stack[s->nunit_stack - 1] != m))
            snprintf(chain + off, sizeof chain - off, " -> %s", cycle_name(m));
        sema_diag(s, SEV_ERROR, 202, node_pos(path), 0, "%s", chain);
        return 1;
    }
    return modules_import(s, u, m, n->name, false, node_pos(path));
}
