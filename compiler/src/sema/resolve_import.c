#include "resolve.h"

#include <stdlib.h>
#include <string.h>

#include "modules.h"
#include "prelude.h"
#include "sema.h"
#include "ast_view.h"
#include "cinclude.h"
#include "lower/cinc_headers.h"
#include "cinclude_int.h"
#include "fsutil.h"
#include "scope.h"
#include "interface.h"
#include "srcmap.h"
#include "ct/ct.h"

/* `cinclude` is resolved from the compiler-provided C99 table, never from a
   rebuilt interface: prelude/c99.craft is a provided unit, its declarations are
   deliberately non-pub, and FILE lives in its unit scope (an extern block),
   so the exporter is built from the in-process module.  Each declaration
   carries the header C99 declares it in as a trailing `// header: <file>`
   comment; that comment is the only link between a name and its header
   (plan requirement 5b, Q73). */

static Module *c99_module(Sema *s) {
    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->rel && strcmp(s->mods[i]->rel, "c99.craft") == 0 &&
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
   Craft unit, so `modules_import` records the qualifier and the ImportRec
   without ever loading or rebuilding anything. */
static Module *cinclude_module(Sema *s, const char *header) {
    Module *m;

    for (uint32_t i = 0; i < s->nmods; i++)
        if (s->mods[i]->root && strcmp(s->mods[i]->root, "cinclude") == 0 &&
            s->mods[i]->rel && strcmp(s->mods[i]->rel, header) == 0 &&
            s->mods[i]->real && strcmp(s->mods[i]->real, header) == 0)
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

/* Where a `cinclude` header is found on the Craft search path (§3.3, Q2):
   the unit's directory for a quoted include, then the -I directories, then
   the std directory.  NULL when no Craft root holds it — a system header
   only the C compiler resolves, which the compiler-provided C99 table
   answers (Q73). */
static char *cinc_locate(Sema *s, HirUnit *u, const char *header, bool quoted) {
    const char *src = u && s->map ? srcmap_path(s->map, u->file) : NULL;
    char *p, *real = NULL;

    if (quoted && src) {
        char *dir = fs_dirname(src);

        p = fs_join(dir, header);
        free(dir);
        if (fs_is_regular(p))
            real = fs_realpath(p);
        free(p);
        if (real)
            return real;
    }
    for (uint32_t i = 0; !real && i < s->opts.nincdirs; i++) {
        if (!s->opts.incdirs[i])
            continue;
        p = fs_join(s->opts.incdirs[i], header);
        if (fs_is_regular(p))
            real = fs_realpath(p);
        free(p);
    }
    if (!real && s->opts.std_dir) {
        p = fs_join(s->opts.std_dir, header);
        if (fs_is_regular(p))
            real = fs_realpath(p);
        free(p);
    }
    return real;
}

static void cdefs_push(Sema *s, HirDefs *ds, HirDef *d) {
    HirDef **v = arena_alloc(s->arena, (ds->n + 1) * sizeof *v);

    if (ds->n)
        memcpy(v, ds->v, ds->n * sizeof *v);
    v[ds->n++] = d;
    ds->v = v;
}

/* ---- canonical declarations shared by a unit's cinclude headers ---- */

/* Two headers of one unit repeat the common system typedefs, functions and
   macros they both include.  They are one C declaration, so the translated
   HirDefs must be one Craft declaration too: the first is kept and every
   later identical copy is rewritten to point at it. */
struct CincCanon {
    struct { Sym name; HirDef *def; } *v;
    uint32_t n, cap;
};

typedef struct DefRemap { HirDef *from; HirDef *to; } DefRemap;

static HirDef *canon_find(CincCanon *c, Sym name) {
    for (uint32_t i = 0; c && i < c->n; i++)
        if (c->v[i].name == name)
            return c->v[i].def;
    return NULL;
}

static void canon_add(Sema *s, CincCanon *c, Sym name, HirDef *d) {
    if (!c || !s)
        return;
    if (c->n == c->cap) {
        uint32_t cap = c->cap ? c->cap * 2 : 64;
        void *nv = arena_alloc(s->arena, cap * sizeof *c->v);

        if (c->n)
            memcpy(nv, c->v, c->n * sizeof *c->v);
        c->v = nv;
        c->cap = cap;
    }
    c->v[c->n].name = name;
    c->v[c->n].def = d;
    c->n++;
}

static HirDef *remap_lookup(const DefRemap *r, uint32_t nr, HirDef *d) {
    for (uint32_t i = 0; i < nr; i++)
        if (r[i].from == d)
            return r[i].to;
    return d;
}

static void rewrite_hty(HirTy *t, const DefRemap *r, uint32_t nr) {
    if (!t)
        return;
    if (t->kind == HT_NAME && t->def)
        t->def = remap_lookup(r, nr, t->def);
    for (uint32_t i = 0; i < t->args.n; i++)
        rewrite_hty(t->args.v[i], r, nr);
    rewrite_hty(t->inner, r, nr);
    rewrite_hty(t->inner2, r, nr);
}

static void rewrite_def_refs(HirDef *d, const DefRemap *r, uint32_t nr) {
    if (!d)
        return;
    switch (d->kind) {
    case DK_ALIAS:
        rewrite_hty(d->as.alias.target, r, nr);
        if (d->as.alias.head)
            d->as.alias.head = remap_lookup(r, nr, d->as.alias.head);
        break;
    case DK_STRUCT:
    case DK_UNION:
        for (uint32_t i = 0; i < d->as.agg.fields.n; i++) {
            HirDef *f = d->as.agg.fields.v[i];

            if (f)
                rewrite_hty(f->as.field.ty, r, nr);
        }
        break;
    case DK_FOREIGN_FN:
        rewrite_hty(d->as.fn.ret, r, nr);
        for (uint32_t i = 0; i < d->as.fn.params.n; i++) {
            HirDef *p = d->as.fn.params.v[i];

            if (p)
                rewrite_hty(p->as.local.ty, r, nr);
        }
        break;
    case DK_CONST:
    case DK_VAR:
        rewrite_hty(d->as.cnst.ty, r, nr);
        break;
    case DK_FIELD:
        rewrite_hty(d->as.field.ty, r, nr);
        break;
    default:
        break;
    }
}

static void canon_xlate(Sema *s, HirUnit *u, CincXlate *x) {
    uint32_t total, nr = 0;
    DefRemap *rm;
    CincCanon *canon;

    if (!s || !u || !x)
        return;
    total = x->defs.n + x->skipped.n;
    if (!total)
        return;
    if (!u->cinc_canon)
        u->cinc_canon = arena_alloc(s->arena, sizeof *u->cinc_canon);
    canon = u->cinc_canon;
    rm = xcalloc(total, sizeof *rm);
    for (uint32_t pass = 0; pass < 2; pass++) {
        HirDefs *ds = pass == 0 ? &x->defs : &x->skipped;

        for (uint32_t i = 0; i < ds->n; i++) {
            HirDef *d = ds->v[i];
            HirDef *cd;

            if (!d || !d->name)
                continue;
            cd = canon_find(canon, d->name);
            if (cd) {
                if (cd != d && cinc_same_decl(s, cd, d)) {
                    rm[nr].from = d;
                    rm[nr].to = cd;
                    nr++;
                }
            } else {
                canon_add(s, canon, d->name, d);
            }
        }
    }
    if (!nr) {
        free(rm);
        return;
    }
    /* Rewrite every declaration this header keeps so its types point at the
       canonical copies, then replace the duplicate list entries. */
    for (uint32_t pass = 0; pass < 2; pass++) {
        HirDefs *ds = pass == 0 ? &x->defs : &x->skipped;

        for (uint32_t i = 0; i < ds->n; i++) {
            HirDef *d = ds->v[i];

            if (!d)
                continue;
            if (remap_lookup(rm, nr, d) == d)
                rewrite_def_refs(d, rm, nr);
            else
                ds->v[i] = remap_lookup(rm, nr, d);
        }
    }
    free(rm);
}

/* Translate `header` once for this unit and keep the partition the resolver
   needs: the declarations an unqualified `cinclude` brings into scope, the
   prelude-name skips (Q86) a qualified `use c = cinclude(...)` reaches, and
   the names the translator refused (Q67).  A header no Craft root holds is
   answered by the compiler-provided C99 table (Q73) when the table lists it;
   any other system header is translated through the C compiler's own search
   (Q65 source 1, Q67), except limits.h whose macros are probed too. */
static CincXlate *cinc_xlate(Sema *s, HirUnit *u, const char *header, bool quoted, Pos at) {
    CincXlate *grown, *x;
    char *real;

    for (uint32_t i = 0; i < u->ncinx; i++)
        if (u->cinx[i].name && strcmp(u->cinx[i].name, header) == 0 &&
            u->cinx[i].quoted == quoted)
            return &u->cinx[i];
    grown = arena_alloc(s->arena, (u->ncinx + 1) * sizeof *grown);
    if (u->ncinx)
        memcpy(grown, u->cinx, u->ncinx * sizeof *grown);
    u->cinx = grown;
    x = &grown[u->ncinx++];
    memset(x, 0, sizeof *x);
    x->name = arena_strndup(s->arena, header, strlen(header));
    x->quoted = quoted;
    real = cinc_locate(s, u, header, quoted);
    if (real || strcmp(header, "limits.h") == 0 || !cinc_header_supported(s, header)) {
        CIncUntrSet untr;
        bool use_quoted = real ? quoted : false;

        x->translated = true;
        if (real)
            x->real = arena_strndup(s->arena, real, strlen(real));
        memset(&untr, 0, sizeof untr);
        if (cinclude_translate_full(s, real, header, use_quoted, &s->opts, &x->res,
                                    &untr, at) == 0) {
            x->defs = x->res.defs;
            x->skipped = x->res.skipped_prelude;
            if (untr.n) {
                x->untr = arena_alloc(s->arena, untr.n * sizeof *x->untr);
                for (uint32_t k = 0; k < untr.n; k++) {
                    x->untr[k].name = untr.v[k].name;
                    x->untr[k].hdr = untr.v[k].hdr;
                    x->untr[k].macro = strcmp(untr.v[k].kind, "macro") == 0;
                }
                x->nuntr = untr.n;
            }
        }
        cinc_untr_free(&untr);
        free(real);
        canon_xlate(s, u, x);
    } else {
        Module *m = cinclude_module(s, header);

        if (m && m->exp && m->exp->pub)
            for (uint32_t i = 0; i < m->exp->pub->n; i++) {
                HirDef *d = m->exp->pub->v[i];

                if (!d || !d->name)
                    continue;
                if (cinclude_prelude_name(s, d->name))
                    cdefs_push(s, &x->skipped, d);
                else
                    cdefs_push(s, &x->defs, d);
            }
    }
    return x;
}

/* The module a qualifier `use c = cinclude(...)` names: a synthetic Module
   whose exports are every translated declaration of the header, including
   the prelude-name skips (Q86: `c.free(p)` is how a C function whose name is
   a prelude name is reached).  A table-answered header uses the table
   module `cinclude_module` already built. */
static Module *cinc_module(Sema *s, CincXlate *x) {
    Module *m;
    Exports *exp;

    if (x->mod)
        return x->mod;
    if (!x->translated && x->defs.n == 0 && x->skipped.n == 0 && x->nuntr == 0) {
        x->mod = cinclude_module(s, x->name);
        if (x->mod)
            x->mod->cinx = x;
        return x->mod;
    }
    m = arena_alloc(s->arena, sizeof *m);
    memset(m, 0, sizeof *m);
    m->name = intern(s->in, x->name, strlen(x->name));
    m->path = x->name;
    m->real = x->real ? x->real : x->name;
    m->root = "cinclude";
    m->rel = x->name;
    m->is_c = true;
    m->loaded = true;
    exp = arena_alloc(s->arena, sizeof *exp);
    memset(exp, 0, sizeof *exp);
    exp->pub = scope_new(s, NULL, 1);
    exp->defscope = scope_new(s, NULL, 1);
    for (uint32_t i = 0; i < x->defs.n; i++)
        if (x->defs.v[i] && x->defs.v[i]->name)
            scope_declare(exp->pub, x->defs.v[i]);
    for (uint32_t i = 0; i < x->skipped.n; i++)
        if (x->skipped.v[i] && x->skipped.v[i]->name)
            scope_declare(exp->pub, x->skipped.v[i]);
    m->exp = exp;
    m->cinx = x;
    if (s->nmods == s->capmods) {
        uint32_t cap = s->capmods ? s->capmods * 2 : 8;

        s->mods = xrealloc(s->mods, cap * sizeof *s->mods);
        s->capmods = cap;
    }
    s->mods[s->nmods++] = m;
    x->mod = m;
    return m;
}

/* An unqualified `cinclude` brings the header's declarations into the
   unit's scope as foreign items; the prelude-name skips stay out (Q86), so
   `free` still resolves to the Craft prelude name. */
static void cinc_declare(Sema *s, HirUnit *u, CincXlate *x, Pos at) {
    if (x->declared)
        return;
    x->declared = true;
    for (uint32_t i = 0; i < x->defs.n; i++) {
        HirDef *d = x->defs.v[i];
        HirDef *clash;

        if (!d || !d->name)
            continue;
        if (x->translated)
            d->unit = u;                    /* the translated def belongs to this unit */
        clash = scope_declare(u->scope, d);
        if (clash && clash != d)
            sema_diag(s, SEV_ERROR, 201, at, 0, "'%s' is already declared",
                      intern_str(s->in, d->name, NULL));
    }
}

static int resolve_cinclude(Sema *s, HirUnit *u, const char *header,
                            bool quoted, Sym alias, Pos at) {
    CincXlate *x = cinc_xlate(s, u, header, quoted, at);
    CincResult tab;
    CincRec *grown, *rec;
    const char *src = s->map ? srcmap_path(s->map, u->file) : NULL;
    char *ud = src ? fs_dirname(src) : NULL;

    memset(&tab, 0, sizeof tab);
    if (!x->translated)
        (void)cinclude_macro_hash(s, &s->opts, tab.macro_hash, &tab.cc_id);
    grown = arena_alloc(s->arena, (u->ncincs + 1) * sizeof *grown);
    if (u->ncincs)
        memcpy(grown, u->cincs, u->ncincs * sizeof *grown);
    u->cincs = grown;
    rec = &grown[u->ncincs++];
    cinclude_fill_rec(s, &s->opts, ud, x->real, header, quoted,
                      x->translated ? &x->res : &tab, rec);
    free(ud);
    if (alias)
        return modules_import(s, u, cinc_module(s, x), alias, true, at);
    cinc_declare(s, u, x, at);
    return 0;
}
/* A cycle is reported with the names the user wrote, not the search path:
   `a.craft -> b.craft -> a.craft` (Requirement 8). */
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
           literal path (`include(std/vec.craft)`). */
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
