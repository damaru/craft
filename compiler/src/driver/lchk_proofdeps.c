/* Program check 3 (spec/modules-and-tooling.md section 5, spec/rules.md §B.9):
   cross-unit proof dependency check over @laws .sci sections.  Verifies that
   no law depends on a failed law in another unit, and that a law claiming
   unconditional `proved` does not depend on an `assumed`/`tested` law. */

#include "link.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "proof/sci_laws.h"
#include "sema/fsutil.h"
#include "sema/sexp.h"

static void pd_diag(Diags *d, unsigned code, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    if (!d)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(d, SEV_ERROR, code, (Pos){ 0, 0 }, "%s", buf);
}

static SexpDoc *parse_sci(Arena *a, const char *path, const char *text,
                          size_t len, bool *ok) {
    SrcMap *sm = srcmap_new();
    Diags *td = diags_new(sm);
    FileId f = srcmap_add(sm, path ? path : "<interface>", text, len);
    SexpDoc *doc = sexp_doc_new_in(a);

    *ok = sexp_read(doc, td, f, text, len) != NULL;
    if (!*ok) {
        sexp_doc_free(doc);
        doc = NULL;
    }
    diags_free(td);
    srcmap_free(sm);
    return doc;
}

static bool find_laws_node(const SexpNode *n, Arena *a, SciLawsData *out) {
    const SexpNode *k;

    if (!n || n->kind != SEXP_LIST)
        return false;
    if (sexp_is_atom(sexp_head(n), SCI_LAWS_TAG))
        return sci_laws_parse(n, a, out);
    for (k = n->kids; k; k = k->next) {
        if (find_laws_node(k, a, out))
            return true;
    }
    return false;
}

static bool extract_laws(const SexpDoc *doc, Arena *a, SciLawsData *out) {
    memset(out, 0, sizeof *out);
    if (!doc || !doc->root)
        return false;
    return find_laws_node(doc->root, a, out);
}

typedef struct LawDef {
    const char *unit;
    const char *name;
    const char *status;
    const char **assumes;
    size_t nassumes;
} LawDef;

int lchk_proofdeps(LinkCtx *c) {
    Arena *a;
    size_t n, i, j, k, nlaws = 0, cap = 0;
    LawDef *defs = NULL;
    int rc = 0;

    if (!c || !c->plan)
        return 0;
    n = build_plan_count(c->plan);
    if (n == 0)
        return 0;
    a = arena_new();

    for (i = 0; i < n; i++) {
        const char *iface = build_plan_iface(c->plan, i);
        const char *rel = build_plan_rel(c->plan, i);
        const char *label = (rel && *rel) ? rel : (iface ? iface : "?");
        char *text = NULL;
        size_t len = 0;
        bool ok = false;
        SexpDoc *doc;
        SciLawsData data;

        if (!iface || !*iface || !fs_is_regular(iface))
            continue;
        text = fs_read_all(iface, &len);
        if (!text) {
            pd_diag(c->d, E_406, "cannot read interface '%s'", iface);
            rc = 2;
            goto done;
        }
        doc = parse_sci(a, iface, text, len, &ok);
        free(text);
        if (!ok || !doc) {
            pd_diag(c->d, E_406, "malformed interface '%s'", iface);
            rc = 2;
            goto done;
        }
        if (extract_laws(doc, a, &data)) {
            for (j = 0; j < data.nlaws; j++) {
                if (nlaws == cap) {
                    cap = base_cap_grow(cap, cap + 1, sizeof *defs, "lchk_proofdeps");
                    defs = base_realloc_n(defs, cap, sizeof *defs, "lchk_proofdeps");
                }
                defs[nlaws].unit = arena_strndup(a, label, strlen(label));
                defs[nlaws].name = data.laws[j].name ? data.laws[j].name : "";
                defs[nlaws].status = data.laws[j].status ? data.laws[j].status : "";
                defs[nlaws].assumes = data.laws[j].assumes;
                defs[nlaws].nassumes = data.laws[j].nassumes;
                nlaws++;
            }
        }
        sexp_doc_free(doc);
    }

    for (i = 0; i < nlaws; i++) {
        if (strcmp(defs[i].status, "failed") == 0) {
            pd_diag(c->d, E_406,
                    "proof dependency check: law '%s' in unit '%s' has status 'failed'",
                    defs[i].name, defs[i].unit);
            rc = 1;
            continue;
        }
        for (j = 0; j < defs[i].nassumes; j++) {
            const char *dep = defs[i].assumes[j];

            if (!dep || !*dep)
                continue;
            for (k = 0; k < nlaws; k++) {
                if (strcmp(defs[k].name, dep) != 0)
                    continue;
                if (strcmp(defs[k].status, "failed") == 0) {
                    pd_diag(c->d, E_406,
                            "proof dependency check: law '%s' in '%s' depends on failed law '%s' in '%s'",
                            defs[i].name, defs[i].unit, defs[k].name, defs[k].unit);
                    rc = 1;
                } else if (strcmp(defs[i].status, "proved") == 0 &&
                           (strcmp(defs[k].status, "assumed") == 0 ||
                            strcmp(defs[k].status, "open") == 0)) {
                    pd_diag(c->d, E_406,
                            "proof dependency check: law '%s' in '%s' claims 'proved' but depends on '%s' (%s) in '%s'",
                            defs[i].name, defs[i].unit, defs[k].name,
                            defs[k].status, defs[k].unit);
                    rc = 1;
                }
            }
        }
    }

done:
    free(defs);
    arena_free(a);
    return rc;
}
