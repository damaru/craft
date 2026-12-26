/* `.crafti` reader.
 *
 * `sci_read` parses the s-expression document, records the `(sci N)` version
 * and builds the typed views declared in `sci_doc.h`: the unit identity and
 * hashes, the configuration keys, the imports, the embedded files and the
 * C includes. `@decls` stays in the document for `exports.c`, and sections
 * owned by other milestones go to their registered reader; a section nobody
 * knows is left untouched in the document so it can be written back verbatim.
 *
 * `iface_load` is the file front end. An unknown or newer version is not an
 * error here: the version is recorded and `sci_stale` reports SW_VERSION
 *, so a rebuild can replace it. A malformed document is an error and
 * `sci_read` returns NULL after reporting E114. */

#include "sci_doc.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fsutil.h"

static const char *text_of(const SexpNode *n) {
    if (!n || (n->kind != SEXP_ATOM && n->kind != SEXP_STRING))
        return NULL;
    return n->text;
}

static const char *val_at(const SexpNode *list, size_t i) {
    return text_of(sexp_child(list, i));
}

static const SexpNode *field(const SexpNode *n, const char *tag) {
    const SexpNode *k;

    if (!n || n->kind != SEXP_LIST)
        return NULL;
    for (k = n->kids; k; k = k->next)
        if (k->kind == SEXP_LIST && sexp_is_atom(sexp_head(k), tag))
            return k;
    return NULL;
}

static const char *field_val(const SexpNode *n, const char *tag) {
    return val_at(field(n, tag), 1);
}

static const char *dup(Arena *a, const char *s) {
    return s ? arena_strndup(a, s, strlen(s)) : NULL;
}

static void hash_copy(char out[65], const char *s) {
    size_t n = s ? strlen(s) : 0;

    if (n > 64)
        n = 64;
    if (n)
        memcpy(out, s, n);
    out[n] = 0;
}

/* A search root name. `file`, `include` and `std` are the roots (0, 1,
 * 2); `cc` (-1) says the file is one only the C compiler resolves, so this
 * compiler has no path to re-read it from. An unknown name is also -1. */
static int root_of(const char *s) {
    if (!s)
        return -1;
    if (strcmp(s, "file") == 0)
        return 0;
    if (strcmp(s, "include") == 0)
        return 1;
    if (strcmp(s, "std") == 0)
        return 2;
    return -1;
}

static size_t rec_count(const SexpNode *form, const char *tag) {
    const SexpNode *k;
    size_t n = 0;

    for (k = form ? form->kids : NULL; k; k = k->next)
        if (k->kind == SEXP_LIST && sexp_is_atom(sexp_head(k), tag))
            n++;
    return n;
}

static void read_unit(Sci *sc, Arena *a, const SexpNode *form) {
    const SexpNode *u = field(form, "unit");

    if (!u)
        return;
    sc->unit_rel = dup(a, val_at(u, 1));
    hash_copy(sc->source_hash, field_val(u, "src"));
    sc->provided = field_val(u, "provided") &&
                   strcmp(field_val(u, "provided"), "yes") == 0;
}

static void read_config(Sci *sc, Arena *a, const SexpNode *form) {
    const SexpNode *c = field(form, "config");
    const SexpNode *k;
    uint32_t i = 0;

    if (!c)
        return;
    hash_copy(sc->config_hash, field_val(c, "hash"));
    sc->ncfgkv = (uint32_t)rec_count(c, "kv");
    if (!sc->ncfgkv)
        return;
    sc->cfgkv = arena_alloc(a, sc->ncfgkv * sizeof *sc->cfgkv);
    for (k = c->kids; k; k = k->next) {
        if (k->kind != SEXP_LIST || !sexp_is_atom(sexp_head(k), "kv"))
            continue;
        sc->cfgkv[i].k = dup(a, val_at(k, 1));
        sc->cfgkv[i].v = dup(a, val_at(k, 2));
        i++;
    }
}

static void read_imports(Sci *sc, Arena *a, const SexpNode *form) {
    const SexpNode *k;
    uint32_t i = 0;

    sc->nimports = (uint32_t)rec_count(form, "import");
    if (!sc->nimports)
        return;
    sc->imports = arena_alloc(a, sc->nimports * sizeof *sc->imports);
    memset(sc->imports, 0, sc->nimports * sizeof *sc->imports);
    for (k = form->kids; k; k = k->next) {
        SciImport *im = &sc->imports[i];
        const SexpNode *found, *f;

        if (k->kind != SEXP_LIST || !sexp_is_atom(sexp_head(k), "import"))
            continue;
        im->name = dup(a, val_at(k, 1));
        found = field(k, "found");
        im->root = dup(a, field_val(found, "root"));
        im->rel = dup(a, field_val(found, "rel"));
        hash_copy(im->sci_hash, field_val(k, "sci"));
        im->sci_path = dup(a, field_val(k, "path"));
        im->quoted = true;
        for (f = k->kids; f; f = f->next) {
            if (sexp_is_atom(f, "bare"))
                im->quoted = false;
            else if (sexp_is_atom(f, "quoted"))
                im->quoted = true;
        }
        i++;
    }
}

static void read_embeds(Sci *sc, Arena *a, const SexpNode *form) {
    const SexpNode *k;
    uint32_t i = 0;

    sc->nembeds = (uint32_t)rec_count(form, "embed");
    if (!sc->nembeds)
        return;
    sc->embeds = arena_alloc(a, sc->nembeds * sizeof *sc->embeds);
    memset(sc->embeds, 0, sc->nembeds * sizeof *sc->embeds);
    for (k = form->kids; k; k = k->next) {
        SciEmbed *e = &sc->embeds[i];
        const SexpNode *r;
        const char *rv;
        uint64_t u;

        if (k->kind != SEXP_LIST || !sexp_is_atom(sexp_head(k), "embed"))
            continue;
        e->rel = dup(a, val_at(k, 1));
        r = field(k, "root");
        rv = val_at(r, 1);
        if (sexp_u64(sexp_child(r, 1), &u))
            e->root_kind = (int)u;
        else
            e->root_kind = root_of(rv);
        if (sexp_u64(sexp_child(field(k, "len"), 1), &u))
            e->len = u;
        hash_copy(e->sha, field_val(k, "sha"));
        i++;
    }
}

static void read_cincs(Sci *sc, Arena *a, const SexpNode *form) {
    const SexpNode *k;
    uint32_t i = 0;

    sc->ncincs = (uint32_t)rec_count(form, "cinclude");
    if (!sc->ncincs)
        return;
    sc->cincs = arena_alloc(a, sc->ncincs * sizeof *sc->cincs);
    memset(sc->cincs, 0, sc->ncincs * sizeof *sc->cincs);
    for (k = form->kids; k; k = k->next) {
        CincRec *r = &sc->cincs[i];
        const SexpNode *found;
        const char *spelling;

        if (k->kind != SEXP_LIST || !sexp_is_atom(sexp_head(k), "cinclude"))
            continue;
        r->name = dup(a, val_at(k, 1));
        spelling = val_at(k, 2);
        r->quoted = !(spelling && strcmp(spelling, "bare") == 0);
        found = field(k, "found");
        r->root_kind = root_of(field_val(found, "root"));
        r->rel = dup(a, field_val(found, "rel"));
        hash_copy(r->sha, field_val(k, "sha"));
        hash_copy(r->macros, field_val(k, "macros"));
        /* the C compiler identity the translation ran under; an
           interface written before the field existed reads it as NULL */
        r->cc = dup(a, field_val(k, "cc"));
        i++;
    }
}

static void read_version(Sci *sc, const SexpDoc *doc) {
    const SexpNode *f;

    for (f = doc->root ? doc->root->kids : NULL; f; f = f->next) {
        uint64_t v;

        if (f->kind != SEXP_LIST || !sexp_is_atom(sexp_head(f), "sci"))
            continue;
        if (sexp_u64(sexp_child(f, 1), &v)) {
            sc->version = (uint32_t)v;
            sc->version_known = true;
        }
        return;
    }
}

static void read_build(Sci *sc, const SexpDoc *doc) {
    const SexpNode *f;

    sc->build_id[0] = 0;
    for (f = doc->root ? doc->root->kids : NULL; f; f = f->next) {
        const char *v;

        if (f->kind != SEXP_LIST || !sexp_is_atom(sexp_head(f), "build"))
            continue;
        v = text_of(sexp_child(f, 1));
        if (v) {
            size_t n = strlen(v);
            if (n >= sizeof sc->build_id) n = sizeof sc->build_id - 1;
            memcpy(sc->build_id, v, n);
            sc->build_id[n] = 0;
        }
        return;
    }
}

static bool dispatch(Sci *sc, Sema *s, const SexpSection *sec, bool header_only) {
    const char *nm = sec->name;
    const IfaceKind *kind;

    if (strcmp(nm, SCI_SECTION_UNIT) == 0)
        read_unit(sc, sc->doc->arena, sec->form);
    else if (strcmp(nm, SCI_SECTION_CONFIG) == 0)
        read_config(sc, sc->doc->arena, sec->form);
    else if (strcmp(nm, SCI_SECTION_IMPORTS) == 0)
        read_imports(sc, sc->doc->arena, sec->form);
    else if (strcmp(nm, SCI_SECTION_EMBEDS) == 0)
        read_embeds(sc, sc->doc->arena, sec->form);
    else if (strcmp(nm, SCI_SECTION_CINCS) == 0)
        read_cincs(sc, sc->doc->arena, sec->form);
    else if (!header_only && (kind = iface_kind_find(nm)) != NULL && kind->read)
        return kind->read(s, NULL, sec->form) == 0;
    /* An unknown section stays in sc->doc as its verbatim raw text. */
    return true;
}

static Sci *sci_read_opts(Sema *s, const char *path, const char *text, size_t len,
                          Arena *doc_arena, bool header_only) {
    Arena *a;
    SexpDoc *doc;
    SexpSection *heap;
    FileId file = 0;
    char *copy;
    Sci *sc;
    size_t i;

    if (!s || !s->arena || !s->diags || !text)
        return NULL;
    a = doc_arena ? doc_arena : s->arena;
    copy = arena_strndup(a, text, len);

    doc = arena_alloc(a, sizeof *doc);
    memset(doc, 0, sizeof *doc);
    doc->arena = a;
    doc->own_arena = false;
    {
        Diags *tmp_d = diags_new(NULL);
        bool ok = sexp_read(doc, tmp_d, 0, copy, len);

        diags_free(tmp_d);
        if (!ok) {
            free(doc->secs);
            memset(doc, 0, sizeof *doc);
            doc->arena = a;
            doc->own_arena = false;
            if (s->map)
                file = srcmap_add(s->map, path ? path : "<interface>", copy, len);
            (void)sexp_read(doc, s->diags, file, copy, len);
            free(doc->secs);
            return NULL;
        }
    }
    heap = doc->secs;
    if (doc->nsec) {
        SexpSection *v = arena_alloc(a, doc->nsec * sizeof *v);

        memcpy(v, heap, doc->nsec * sizeof *v);
        doc->secs = v;
        doc->capsec = doc->nsec;
    }
    free(heap);

    sc = arena_alloc(a, sizeof *sc);
    memset(sc, 0, sizeof *sc);
    sc->doc = doc;
    read_version(sc, doc);
    read_build(sc, doc);
    for (i = 0; i < doc->nsec; i++)
        if (!dispatch(sc, s, &doc->secs[i], header_only))
            return NULL;
    return sc;
}

Sci *sci_read(Sema *s, const char *path, const char *text, size_t len) {
    return sci_read_opts(s, path, text, len, NULL, false);
}

Sci *sci_read_into(Sema *s, const char *path, const char *text, size_t len, Arena *doc_arena) {
    return sci_read_opts(s, path, text, len, doc_arena, false);
}

static Sci *iface_load_opts(Sema *s, const char *path, Arena *doc_arena, bool header_only) {
    size_t n = 0;
    char *buf;
    Sci *sc;

    if (!s || !path)
        return NULL;
    if (s->opts.trace_io)
        fprintf(stderr, "craft: trace-io: read interface %s\n", path);
    buf = fs_read_all(path, &n);
    if (!buf)
        return NULL;
    sc = sci_read_opts(s, path, buf, n, doc_arena, header_only);
    free(buf);
    return sc;
}

Sci *iface_load(Sema *s, const char *path) {
    return iface_load_opts(s, path, NULL, false);
}

Sci *iface_load_into(Sema *s, const char *path, Arena *doc_arena) {
    return iface_load_opts(s, path, doc_arena, false);
}

Sci *iface_load_header(Sema *s, const char *path) {
    return iface_load_opts(s, path, NULL, true);
}
