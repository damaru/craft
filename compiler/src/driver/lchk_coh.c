/* Program check 1 (spec/rules.md §H.2/H.3, spec/modules-and-tooling.md §5):
   cross-unit protocol implementation coherence check. Inspects every unit's
   .sci interface for `(implement...)` records and reports E406 naming both
   units when two distinct units implement the same (protocol, head) pair. */

#include "link.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "base/strbuf.h"
#include "sema/fsutil.h"
#include "sema/sexp.h"

static void coh_diag(Diags *d, unsigned code, const char *fmt, ...) {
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

typedef struct SatEntry {
    const char *key;
    const char *unit;
} SatEntry;

static void collect_sats(const SexpNode *n, Arena *a, const char *unit,
                         SatEntry **arr, size_t *len, size_t *cap) {
    const SexpNode *k;

    if (!n || n->kind != SEXP_LIST)
        return;
    if (sexp_is_atom(sexp_head(n), "implement") && n->kids->next) {
        /* Canonical key: "(req arg1...)" from the first two children after "implement"
           or the full head list when formatted as (implement (Req Type...)). */
        Sb sb;
        const SexpNode *c = n->kids->next;

        sb_init(&sb);
        sexp_write(&sb, c);
        if (c->next && (c->kind != SEXP_LIST || sexp_is_atom(sexp_head(c), "req"))) {
            sb_putc(&sb, ' ');
            sexp_write(&sb, c->next);
        }
        if (*len == *cap) {
            *cap = base_cap_grow(*cap, *cap + 1, sizeof **arr, "lchk_coh");
            *arr = base_realloc_n(*arr, *cap, sizeof **arr, "lchk_coh");
        }
        (*arr)[*len].key = arena_strndup(a, sb_str(&sb), sb.n);
        (*arr)[*len].unit = unit;
        (*len)++;
        sb_free(&sb);
        return;
    }
    for (k = n->kids; k; k = k->next)
        collect_sats(k, a, unit, arr, len, cap);
}

int lchk_coh(LinkCtx *c) {
    Arena *a;
    size_t n, i, j;
    SatEntry *sats = NULL;
    size_t nsats = 0, cap = 0;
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

        if (!iface || !*iface || !fs_is_regular(iface))
            continue;
        text = fs_read_all(iface, &len);
        if (!text) {
            coh_diag(c->d, E_406, "cannot read interface '%s'", iface);
            rc = 2;
            goto done;
        }
        doc = parse_sci(a, iface, text, len, &ok);
        free(text);
        if (!ok || !doc) {
            coh_diag(c->d, E_406, "malformed interface '%s'", iface);
            rc = 2;
            goto done;
        }
        collect_sats(doc->root, a, arena_strndup(a, label, strlen(label)),
                     &sats, &nsats, &cap);
        sexp_doc_free(doc);
    }

    for (i = 0; i < nsats; i++) {
        for (j = i + 1; j < nsats; j++) {
            if (strcmp(sats[i].key, sats[j].key) == 0 &&
                strcmp(sats[i].unit, sats[j].unit) != 0) {
                coh_diag(c->d, E_406,
                         "coherence check: duplicate implementation '%s' in '%s' and '%s'",
                         sats[i].key, sats[i].unit, sats[j].unit);
                rc = 1;
            }
        }
    }

done:
    free(sats);
    arena_free(a);
    return rc;
}
