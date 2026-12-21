#include "sci_fnsum.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "sema/interface.h"
#include "sema/sci_doc.h"
#include "sema/sci_sections.h"

#include "base/diag.h"
#include "sema/fsutil.h"
#include "base/codes.h"
/* Per-Sema/per-unit @fnsum records attached by the emitter or a driver step.
   The entries live in a fixed static table (no heap per entry) and every
   record, name and callee is allocated in the Sema arena, so nothing leaks
   with the Sema. */
#define FNSUM_MAX 64

typedef struct FnsumEntry {
    const Sema *s;
    const HirUnit *u;
    Arena *a;
    SciFnsumRec *recs;
    size_t n;
    size_t cap;
} FnsumEntry;

static FnsumEntry fnsum_entries[FNSUM_MAX];

static FnsumEntry *entry_find(const Sema *s, const HirUnit *u, bool create) {
    size_t i;
    FnsumEntry *free_e = NULL;

    for (i = 0; i < FNSUM_MAX; i++) {
        if (fnsum_entries[i].s == s && fnsum_entries[i].u == u &&
            s != NULL && u != NULL)
            return &fnsum_entries[i];
        if (!free_e && !fnsum_entries[i].s)
            free_e = &fnsum_entries[i];
    }
    if (!create || !free_e || !s || !s->arena)
        return NULL;
    free_e->s = s;
    free_e->u = u;
    free_e->a = s->arena;
    free_e->recs = NULL;
    free_e->n = 0;
    free_e->cap = 0;
    return free_e;
}

static char *fnsum_dup(Arena *a, const char *s, size_t n) {
    return arena_strndup(a, s ? s : "", s ? n : 0);
}

static bool callee_has(const SciFnsumRec *r, const char *c) {
    size_t i;

    for (i = 0; i < r->ncallees; i++)
        if (r->callees[i] && strcmp(r->callees[i], c) == 0)
            return true;
    return false;
}

bool sci_fnsum_add(Sema *s, const HirUnit *u, const SciFnsumRec *rec) {
    FnsumEntry *e;
    SciFnsumRec *r = NULL;
    size_t i;
    const char *name;
    Arena *a;

    if (!s || !u || !rec || !rec->cname || !*rec->cname)
        return false;
    if (rec->ncallees && !rec->callees)
        return false;
    e = entry_find(s, u, true);
    if (!e)
        return false;
    a = e->a;
    for (i = 0; i < e->n; i++)
        if (e->recs[i].cname && strcmp(e->recs[i].cname, rec->cname) == 0) {
            r = &e->recs[i];
            break;
        }
    if (!r) {
        if (e->n == e->cap) {
            size_t cap = e->cap ? e->cap * 2 : 8;
            SciFnsumRec *v = arena_alloc(a, cap * sizeof *v);

            if (e->n)
                memcpy(v, e->recs, e->n * sizeof *v);
            e->recs = v;
            e->cap = cap;
        }
        r = &e->recs[e->n++];
        memset(r, 0, sizeof *r);
        name = fnsum_dup(a, rec->cname, strlen(rec->cname));
        r->cname = name;
    }
    r->bits |= rec->bits;
    for (i = 0; i < rec->ncallees; i++) {
        const char *c = rec->callees[i];
        const char **v;

        if (!c || *c == '\0' || callee_has(r, c))
            continue;
        v = arena_alloc(a, (r->ncallees + 1) * sizeof *v);
        if (r->ncallees)
            memcpy(v, r->callees, r->ncallees * sizeof *v);
        v[r->ncallees] = fnsum_dup(a, c, strlen(c));
        r->callees = v;
        r->ncallees++;
    }
    return true;
}

void sci_fnsum_reset(Sema *s, const HirUnit *u) {
    size_t i;

    if (!s || !u)
        return;
    for (i = 0; i < FNSUM_MAX; i++)
        if (fnsum_entries[i].s == s && fnsum_entries[i].u == u) {
            memset(&fnsum_entries[i], 0, sizeof fnsum_entries[i]);
            return;
        }
}

bool sci_fnsum_parse(const SexpNode *section, Arena *a,
                     SciFnsumRec **out, size_t *n) {
    const SexpNode *r;
    SciFnsumRec *v;
    size_t cnt = 0, i = 0;

    if (out)
        *out = NULL;
    if (n)
        *n = 0;
    if (!section || !a || !sexp_is_atom(sexp_head(section), "@fnsum"))
        return false;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next)
        cnt++;
    v = cnt ? arena_alloc(a, cnt * sizeof *v) : NULL;
    for (r = section->kids ? section->kids->next : NULL; r; r = r->next) {
        const SexpNode *k;
        size_t len = 0;
        const char *cn;
        bool seen_caps = false, seen_calls = false;

        if (r->kind != SEXP_LIST || !sexp_is_atom(sexp_head(r), "fn"))
            return false;
        cn = sexp_str_data(sexp_child(r, 1), &len);
        if (!cn || len == 0)
            return false;
        memset(&v[i], 0, sizeof v[i]);
        v[i].cname = arena_strndup(a, cn, len);
        for (k = sexp_child(r, 2); k; k = k->next) {
            if (sexp_is_atom(sexp_head(k), "caps")) {
                uint64_t bits = 0;
                const SexpNode *bn = sexp_child(k, 1);

                if (seen_caps || sexp_child_count(k) != 2 ||
                    !sexp_u64(bn, &bits) || bits > UINT32_MAX)
                    return false;
                v[i].bits = (uint32_t)bits;
                seen_caps = true;
            } else if (sexp_is_atom(sexp_head(k), "calls")) {
                const SexpNode *c;
                size_t nc = 0, j = 0;

                if (seen_calls)
                    return false;
                for (c = k->kids ? k->kids->next : NULL; c; c = c->next)
                    nc++;
                if (nc) {
                    const char **cs = arena_alloc(a, nc * sizeof *cs);

                    for (c = k->kids ? k->kids->next : NULL; c; c = c->next) {
                        size_t cl = 0;
                        const char *s = sexp_str_data(c, &cl);

                        if (!s || cl == 0)
                            return false;
                        cs[j++] = arena_strndup(a, s, cl);
                    }
                    v[i].callees = cs;
                    v[i].ncallees = nc;
                }
                seen_calls = true;
            } else {
                return false;
            }
        }
        i++;
    }
    if (out)
        *out = v;
    if (n)
        *n = i;
    return true;
}

void sci_fnsum_write(const SciFnsumRec *recs, size_t n, Arena *a, Sb *out) {
    SexpNode **kids;
    SexpNode *form;
    size_t i;

    if (!a || !out || !recs || !n)
        return;
    kids = arena_alloc(a, (n + 1) * sizeof *kids);
    kids[0] = sexp_make_atom(a, "@fnsum");
    for (i = 0; i < n; i++) {
        SexpNode *k[4];
        SexpNode *caps, *calls;
        SexpNode **cv;
        const char *cn = recs[i].cname ? recs[i].cname : "";
        char bits[24];
        size_t j, nc = recs[i].ncallees;

        snprintf(bits, sizeof bits, "%lu", (unsigned long)recs[i].bits);
        caps = sexp_make_list(a, (SexpNode *[]){
            sexp_make_atom(a, "caps"),
            sexp_make_atom(a, bits)
        }, 2);
        cv = arena_alloc(a, (nc + 1) * sizeof *cv);
        cv[0] = sexp_make_atom(a, "calls");
        for (j = 0; j < nc; j++) {
            const char *c = recs[i].callees && recs[i].callees[j]
                                ? recs[i].callees[j] : "";
            cv[j + 1] = sexp_make_string(a, c, strlen(c));
        }
        calls = sexp_make_list(a, cv, nc + 1);
        k[0] = sexp_make_atom(a, "fn");
        k[1] = sexp_make_string(a, cn, strlen(cn));
        k[2] = caps;
        k[3] = calls;
        kids[i + 1] = sexp_make_list(a, k, 4);
    }
    form = sexp_make_list(a, kids, n + 1);
    sexp_write(out, form);
    sb_putc(out, '\n');
}

static int fnsum_write(Sema *s, const HirUnit *u, Sb *out) {
    FnsumEntry *e = entry_find(s, u, false);
    Arena *a;
    size_t n;
    SciFnsumRec *recs;

    if (!e || !e->n)
        return 0;
    a = arena_new();
    n = e->n;
    recs = arena_alloc(a, n * sizeof *recs);
    memcpy(recs, e->recs, n * sizeof *recs);
    sci_fnsum_write(recs, n, a, out);
    arena_free(a);
    return 0;
}

static int fnsum_read(Sema *s, Module *m, const SexpNode *section) {
    Arena *a = arena_new();
    SciFnsumRec *recs = NULL;
    size_t n = 0;
    bool ok = sci_fnsum_parse(section, a, &recs, &n);

    (void)s;
    (void)m;
    (void)recs;
    arena_free(a);
    return ok ? 0 : 1;
}

int sci_fnsum_register(void) {
    const IfaceKind *k = iface_kind_find(SCI_SECTION_FNSUM);

    if (k)
        return k->write == fnsum_write && k->read == fnsum_read ? 0 : -1;
    return iface_register_kind(SCI_SECTION_FNSUM, fnsum_write,
                               fnsum_read) == 0 ? 0 : -1;
}

bool summary_from_iface(Sema *sema, Arena *a, const char *path,
                        Summary **out, Diags *d) {
    Summary *sum = summary_new(a);
    char *text;
    size_t len = 0;
    SexpDoc *doc;
    SexpNode *root;
    const SexpSection *sec;

    (void)sema;
    if (!a || !out || !d)
        return false;
    *out = sum;
    if (!sum)
        return false;
    if (!path || !fs_is_regular(path))
        return true;
    text = fs_read_all(path, &len);
    if (!text)
        return true;
    doc = sexp_doc_new();
    root = sexp_read(doc, d, 0, text, len);
    if (!root) {
        sexp_doc_free(doc);
        free(text);
        return false;
    }
    sec = sexp_section_find(doc, "fnsum");
    if (sec && sec->form) {
        SciFnsumRec *recs = NULL;
        size_t nr = 0, i;

        if (!sci_fnsum_parse(sec->form, a, &recs, &nr)) {
            diag_add(d, SEV_ERROR, E_406, (Pos){ 0, 0 },
                     "malformed @fnsum section in '%s'", path);
            sexp_doc_free(doc);
            free(text);
            return false;
        }
        for (i = 0; i < nr; i++) {
            uint32_t c;

            summary_fn(sum, recs[i].cname);
            for (c = 0; c < (uint32_t)CAP_COUNT; c++)
                if (recs[i].bits & (1u << c))
                    summary_use(sum, (Cap)c);
            for (c = 0; c < recs[i].ncallees; c++)
                summary_call(sum, recs[i].callees[c]);
        }
    }
    sexp_doc_free(doc);
    free(text);
    return true;
}
