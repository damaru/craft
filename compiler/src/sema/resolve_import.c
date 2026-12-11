#include "resolve.h"

#include <string.h>

#include "modules.h"
#include "prelude.h"
#include "sema.h"
#include "ast_view.h"
#include "cinclude.h"
#include "scope.h"
#include "interface.h"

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

static void record_cinclude(Sema *s, HirUnit *u, const char *header, bool quoted) {
    CincRec *grown = arena_alloc(s->arena, (u->ncincs + 1) * sizeof *grown);
    CincRec *r;

    if (u->ncincs)
        memcpy(grown, u->cincs, u->ncincs * sizeof *grown);
    u->cincs = grown;
    r = &grown[u->ncincs++];
    memset(r, 0, sizeof *r);
    r->name = header;
    r->quoted = quoted;
    r->root_kind = 0;
    r->rel = header;
}

static int resolve_cinclude(Sema *s, HirUnit *u, const char *header,
                            bool quoted, Sym alias, Pos at) {
    Module *m;

    record_cinclude(s, u, header, quoted);
    m = cinclude_module(s, header);
    return modules_import(s, u, m, alias, true, at);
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
        text = intern_str(s->in, path->name, NULL);
    } else {
        sema_diag(s, SEV_ERROR, 200, node_pos(path), 0,
                  "a computed import path is not supported before M2d");
        return 1;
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

        off += (size_t)snprintf(chain + off, sizeof chain - off, "import cycle:");
        for (uint32_t i = 0; i < s->nunit_stack && off < sizeof chain; i++)
            off += (size_t)snprintf(chain + off, sizeof chain - off, "%s%s",
                                    i ? " -> " : " ", s->unit_stack[i]->path);
        if (off < sizeof chain)
            snprintf(chain + off, sizeof chain - off, " -> %s", m->path);
        sema_diag(s, SEV_ERROR, 202, node_pos(path), 0, "%s", chain);
        return 1;
    }
    return modules_import(s, u, m, n->name, false, node_pos(path));
}
