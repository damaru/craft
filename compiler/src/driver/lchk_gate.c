/* Program check 5 (spec/modules-and-tooling.md section 5, spec/rules.md §G.4.5):
   program-wide proof gate check over @laws .sci sections.  Enforces the
   strictest required gate level across all linked units (`assumed` < `tested`
   < `proved` < `proved-strict`), reporting E406 on any law below the gate. */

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

static void gate_diag(Diags *d, unsigned code, const char *fmt, ...) {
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

static int parse_gate(const char *s) {
    if (!s || !*s)
        return -1;
    if (strcmp(s, "assumed") == 0)
        return 0;
    if (strcmp(s, "tested") == 0)
        return 1;
    if (strcmp(s, "proved") == 0)
        return 2;
    if (strcmp(s, "proved-strict") == 0)
        return 3;
    return -1;
}

static const char *gate_str(int g) {
    switch (g) {
    case 0: return "assumed";
    case 1: return "tested";
    case 2: return "proved";
    case 3: return "proved-strict";
    default: return "none";
    }
}

static int status_rank(const char *st) {
    if (!st)
        return -1;
    if (strcmp(st, "failed") == 0)
        return -1;
    if (strcmp(st, "proved") == 0)
        return 3;
    if (strcmp(st, "proved-prelude") == 0 || strcmp(st, "axiom") == 0)
        return 2;
    if (strcmp(st, "tested") == 0 || strcmp(st, "runtime") == 0 ||
        strcmp(st, "checked") == 0 || strcmp(st, "proved-assuming") == 0)
        return 1;
    /* "assumed", "open" */
    return 0;
}

typedef struct UnitLaws {
    const char *label;
    SciLawsData data;
    bool present;
} UnitLaws;

int lchk_gate(LinkCtx *c) {
    Arena *a;
    size_t n, i, j;
    UnitLaws *ul = NULL;
    int req = -1;
    int rc = 0;

    if (!c || !c->plan)
        return 0;
    n = build_plan_count(c->plan);
    if (n == 0)
        return 0;
    a = arena_new();
    ul = xcalloc(n, sizeof *ul);

    for (i = 0; i < n; i++) {
        const char *iface = build_plan_iface(c->plan, i);
        const char *rel = build_plan_rel(c->plan, i);
        const char *label = (rel && *rel) ? rel : (iface ? iface : "?");
        char *text = NULL;
        size_t len = 0;
        bool ok = false;
        SexpDoc *doc;

        ul[i].label = arena_strndup(a, label, strlen(label));
        if (!iface || !*iface || !fs_is_regular(iface))
            continue;
        text = fs_read_all(iface, &len);
        if (!text) {
            gate_diag(c->d, E_406, "cannot read interface '%s'", iface);
            rc = 2;
            goto done;
        }
        doc = parse_sci(a, iface, text, len, &ok);
        free(text);
        if (!ok || !doc) {
            gate_diag(c->d, E_406, "malformed interface '%s'", iface);
            rc = 2;
            goto done;
        }
        if (extract_laws(doc, a, &ul[i].data)) {
            int g = parse_gate(ul[i].data.gate);

            ul[i].present = true;
            if (g > req)
                req = g;
        }
        sexp_doc_free(doc);
    }

    if (req < 0)
        goto done;

    for (i = 0; i < n; i++) {
        if (!ul[i].present)
            continue;
        for (j = 0; j < ul[i].data.nlaws; j++) {
            const SciLawRec *r = &ul[i].data.laws[j];
            int rank = status_rank(r->status);

            if (rank < req) {
                gate_diag(c->d, E_406,
                          "gate check: law '%s' in '%s' has status '%s', below required gate '%s'",
                          r->name ? r->name : "?", ul[i].label,
                          r->status ? r->status : "?", gate_str(req));
                rc = 1;
            }
        }
    }

done:
    free(ul);
    arena_free(a);
    return rc;
}
