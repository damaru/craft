#include "proof/sci_laws.h"

#include <string.h>

#include "sema/interface.h"
#include "sema/sci_doc.h"
#include "sema/prelude.h"
#include "sema/sci_sections.h"

#define LAWS_MAX 64

typedef struct LawsSlot {
    Sema *s;
    const HirUnit *u;
    SciLawsData data;
} LawsSlot;

static LawsSlot laws_slots[LAWS_MAX];

static char *ldup(Arena *a, const char *s) {
    size_t n;

    if (!s || !a)
        return NULL;
    n = strlen(s);
    return arena_strndup(a, s, n);
}

static LawsSlot *slot_find(Sema *s, const HirUnit *u, bool create) {
    LawsSlot *free_s = NULL;
    size_t i;

    for (i = 0; i < LAWS_MAX; i++) {
        if (laws_slots[i].s == s && laws_slots[i].u == u)
            return &laws_slots[i];
        if (!free_s && !laws_slots[i].s)
            free_s = &laws_slots[i];
    }
    if (!create || !free_s)
        return NULL;
    memset(free_s, 0, sizeof *free_s);
    free_s->s = s;
    free_s->u = u;
    return free_s;
}

bool sci_laws_set(Sema *s, const HirUnit *u, const SciLawsData *data) {
    LawsSlot *sl;
    Arena *a;
    size_t i, j;

    if (!s || !u || !data)
        return false;
    sl = slot_find(s, u, true);
    if (!sl)
        return false;
    a = s->arena;
    memset(&sl->data, 0, sizeof sl->data);
    sl->data.prelude_sha256 = ldup(a, data->prelude_sha256);
    sl->data.gate = ldup(a, data->gate);
    if (data->nlaws > 0 && data->laws) {
        sl->data.laws = arena_alloc(a, data->nlaws * sizeof *sl->data.laws);
        sl->data.nlaws = data->nlaws;
        for (i = 0; i < data->nlaws; i++) {
            sl->data.laws[i].name = ldup(a, data->laws[i].name);
            sl->data.laws[i].status = ldup(a, data->laws[i].status);
            sl->data.laws[i].nassumes = data->laws[i].nassumes;
            if (data->laws[i].nassumes > 0 && data->laws[i].assumes) {
                const char **v = arena_alloc(a, data->laws[i].nassumes * sizeof *v);

                for (j = 0; j < data->laws[i].nassumes; j++)
                    v[j] = ldup(a, data->laws[i].assumes[j]);
                sl->data.laws[i].assumes = v;
            } else {
                sl->data.laws[i].assumes = NULL;
            }
        }
    }
    return true;
}

void sci_laws_reset(Sema *s, const HirUnit *u) {
    size_t i;

    for (i = 0; i < LAWS_MAX; i++) {
        if (laws_slots[i].s == s && laws_slots[i].u == u)
            memset(&laws_slots[i], 0, sizeof laws_slots[i]);
    }
}

static bool node_str(const SexpNode *n, Arena *a, const char **out) {
    const char *p = NULL;
    size_t len = 0;

    if (!n)
        return false;
    if (n->kind == SEXP_STRING)
        p = sexp_str_data(n, &len);
    else if (n->kind == SEXP_ATOM)
        p = sexp_atom_text(n, &len);
    else
        return false;
    if (!p)
        return false;
    *out = arena_strndup(a, p, len);
    return true;
}

bool sci_laws_parse(const SexpNode *section, Arena *a, SciLawsData *out) {
    const SexpNode *k;
    size_t nlaws = 0, idx = 0;

    if (!section || !a || !out)
        return false;
    memset(out, 0, sizeof *out);
    if (section->kind != SEXP_LIST || !sexp_is_atom(sexp_head(section), SCI_LAWS_TAG))
        return false;

    /* Count (law ...) entries first. */
    for (k = section->kids ? section->kids->next : NULL; k; k = k->next) {
        if (k->kind == SEXP_LIST && sexp_is_atom(sexp_head(k), "law"))
            nlaws++;
    }
    if (nlaws > 0) {
        out->laws = arena_alloc(a, nlaws * sizeof *out->laws);
        memset(out->laws, 0, nlaws * sizeof *out->laws);
        out->nlaws = nlaws;
    }

    for (k = section->kids ? section->kids->next : NULL; k; k = k->next) {
        const SexpNode *h;

        if (k->kind != SEXP_LIST)
            continue;
        h = sexp_head(k);
        if (sexp_is_atom(h, "prelude-sha256") && k->kids->next) {
            (void)node_str(k->kids->next, a, &out->prelude_sha256);
        } else if (sexp_is_atom(h, "gate") && k->kids->next) {
            (void)node_str(k->kids->next, a, &out->gate);
        } else if (sexp_is_atom(h, "law") && idx < nlaws) {
            const SexpNode *nm = k->kids->next;
            const SexpNode *st = nm ? nm->next : NULL;
            const SexpNode *as = st ? st->next : NULL;
            SciLawRec *r = &out->laws[idx++];

            if (!node_str(nm, a, &r->name) || !node_str(st, a, &r->status))
                return false;
            if (as && as->kind == SEXP_LIST && sexp_is_atom(sexp_head(as), "assumes")) {
                size_t na = 0, ai = 0;
                const SexpNode *ak;

                for (ak = as->kids->next; ak; ak = ak->next)
                    na++;
                if (na > 0) {
                    r->assumes = arena_alloc(a, na * sizeof *r->assumes);
                    r->nassumes = na;
                    for (ak = as->kids->next; ak && ai < na; ak = ak->next)
                        if (!node_str(ak, a, &r->assumes[ai++]))
                            return false;
                }
            }
        }
    }
    return true;
}

void sci_laws_write(const SciLawsData *data, Arena *a, Sb *out) {
    size_t nkids = 1, pos = 0, i, j;
    SexpNode **kids;
    SexpNode *form;

    if (!data || !a || !out)
        return;
    if (!data->prelude_sha256 && !data->gate && data->nlaws == 0)
        return;
    if (data->prelude_sha256 && data->prelude_sha256[0])
        nkids++;
    if (data->gate && data->gate[0])
        nkids++;
    nkids += data->nlaws;

    kids = arena_alloc(a, nkids * sizeof *kids);
    kids[pos++] = sexp_make_atom(a, SCI_LAWS_TAG);

    if (data->prelude_sha256 && data->prelude_sha256[0]) {
        SexpNode *pk[2];

        pk[0] = sexp_make_atom(a, "prelude-sha256");
        pk[1] = sexp_make_string(a, data->prelude_sha256, strlen(data->prelude_sha256));
        kids[pos++] = sexp_make_list(a, pk, 2);
    }
    if (data->gate && data->gate[0]) {
        SexpNode *gk[2];

        gk[0] = sexp_make_atom(a, "gate");
        gk[1] = sexp_make_string(a, data->gate, strlen(data->gate));
        kids[pos++] = sexp_make_list(a, gk, 2);
    }
    for (i = 0; i < data->nlaws; i++) {
        const SciLawRec *r = &data->laws[i];
        SexpNode *lk[4];
        size_t nl = 3;

        lk[0] = sexp_make_atom(a, "law");
        lk[1] = sexp_make_string(a, r->name ? r->name : "",
                              r->name ? strlen(r->name) : 0);
        lk[2] = sexp_make_string(a, r->status ? r->status : "assumed",
                              r->status ? strlen(r->status) : 7);
        if (r->nassumes > 0 && r->assumes) {
            SexpNode **ak = arena_alloc(a, (r->nassumes + 1) * sizeof *ak);

            ak[0] = sexp_make_atom(a, "assumes");
            for (j = 0; j < r->nassumes; j++)
                ak[j + 1] = sexp_make_string(a, r->assumes[j] ? r->assumes[j] : "",
                                          r->assumes[j] ? strlen(r->assumes[j]) : 0);
            lk[nl++] = sexp_make_list(a, ak, r->nassumes + 1);
        }
        kids[pos++] = sexp_make_list(a, lk, nl);
    }
    form = sexp_make_list(a, kids, pos);
    sexp_write(out, form);
    sb_putc(out, '\n');
}

static int laws_write_cb(Sema *s, const HirUnit *u, Sb *out) {
    LawsSlot *sl = slot_find(s, u, false);
    SciLawsData fallback;
    Arena *a;

    a = arena_new();
    if (!sl) {
        char hash[65];

        /* Interface rebuilds (e.g. build_order's ensure_current) run without
           the proof pass, but @laws still records the prelude/laws.craft hash so
           every unit of a program can be checked against the same prelude. */
        (void)prelude_sha256(s, hash);
        memset(&fallback, 0, sizeof fallback);
        fallback.prelude_sha256 = hash;
        sci_laws_write(&fallback, a, out);
    } else {
        sci_laws_write(&sl->data, a, out);
    }
    arena_free(a);
    return 0;
}

static int laws_read_cb(Sema *s, Module *m, const SexpNode *section) {
    Arena *a = arena_new();
    SciLawsData d;
    bool ok = sci_laws_parse(section, a, &d);

    (void)s;
    (void)m;
    arena_free(a);
    return ok ? 0 : 1;
}

int sci_laws_register(void) {
    const IfaceKind *k = iface_kind_find(SCI_SECTION_LAWS);

    if (k)
        return (k->write == laws_write_cb && k->read == laws_read_cb) ? 0 : -1;
    return iface_register_kind(SCI_SECTION_LAWS, laws_write_cb, laws_read_cb) == 0 ? 0 : -1;
}
