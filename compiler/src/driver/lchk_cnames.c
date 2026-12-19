/* Program check 2 (spec/modules-and-tooling.md section 5): no two units emit
   an external definition of the same C name (spec/language.md sections 2.1
   and 6.8).  The defined external names of a unit are its @cexports records;
   a duplicate is E406 naming the symbol and both units. */

#include "link.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "base/arena.h"
#include "base/codes.h"
#include "base/diag.h"
#include "base/srcmap.h"
#include "sci_m6.h"
#include "sema/fsutil.h"
#include "sema/sexp.h"

typedef struct SeenName {
    const char *cname;
    const char *unit;
    size_t unit_index;
} SeenName;

static void chk_diag(Diags *d, unsigned code, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    if (!d)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(d, SEV_ERROR, code, (Pos){ 0, 0 }, "%s", buf);
}

/* Parse an interface document without a Sema or SrcMap of the caller.  The
   parser's own diagnostics are discarded because every failure is reported
   by the check with the interface path. */
static SexpDoc *parse_iface(Arena *a, const char *path, const char *text,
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

static const char *unit_label(const BuildPlan *p, size_t i, const char *iface) {
    const char *rel = build_plan_rel(p, i);

    if (rel && *rel)
        return rel;
    return iface && *iface ? iface : "?";
}

int lchk_cnames(LinkCtx *c) {
    Arena *a;
    SeenName *seen = NULL;
    size_t nseen = 0, capseen = 0;
    size_t n, i;
    int rc = 0;

    if (!c || !c->plan)
        return 2;
    a = arena_new();
    n = build_plan_count(c->plan);
    for (i = 0; i < n; i++) {
        const char *iface;

        if (build_plan_skip(c->plan, i) || build_plan_provided(c->plan, i))
            continue;
        iface = build_plan_iface(c->plan, i);
        const char *label = unit_label(c->plan, i, iface);
        char *text;
        size_t len = 0;
        SexpDoc *doc;
        const SexpSection *sec;
        SciCExportRec *recs = NULL;
        size_t nrecs = 0, k;
        bool ok = false;

        if (!iface || !*iface) {
            chk_diag(c->d, E_406, "link check cnames: unit '%s' has no interface",
                     label);
            rc = 2;
            break;
        }
        text = fs_read_all(iface, &len);
        if (!text) {
            chk_diag(c->d, E_404,
                     "link check cnames: cannot read interface '%s' of unit '%s'",
                     iface, label);
            rc = 2;
            break;
        }
        doc = parse_iface(a, iface, text, len, &ok);
        if (!ok || !doc) {
            free(text);
            chk_diag(c->d, E_114,
                     "link check cnames: malformed interface '%s' of unit '%s'",
                     iface, label);
            rc = 2;
            break;
        }
        sec = sexp_section_find(doc, "cexports");
        if (sec && !sci_cexports_parse(sec->form, a, &recs, &nrecs)) {
            free(text);
            sexp_doc_free(doc);
            chk_diag(c->d, E_114,
                     "link check cnames: malformed @cexports section in "
                     "interface '%s' of unit '%s'", iface, label);
            rc = 2;
            break;
        }
        for (k = 0; sec && k < nrecs; k++) {
            const char *cn = recs[k].cname;
            size_t j;

            if (!cn || !*cn)
                continue;
            for (j = 0; j < nseen; j++) {
                if (strcmp(seen[j].cname, cn) != 0)
                    continue;
                if (seen[j].unit_index == i) {
                    chk_diag(c->d, E_406,
                             "external C name '%s' is defined more than once in "
                             "unit '%s'", cn, label);
                } else {
                    chk_diag(c->d, E_406,
                             "external C name '%s' is defined in both unit '%s' "
                             "and unit '%s'", cn, seen[j].unit, label);
                }
                rc = 1;
                break;
            }
            if (j == nseen) {
                if (nseen == capseen) {
                    size_t cap = capseen ? capseen * 2 : 16;

                    seen = xrealloc(seen, cap * sizeof *seen);
                    capseen = cap;
                }
                seen[nseen].cname = cn;
                seen[nseen].unit = label;
                seen[nseen].unit_index = i;
                nseen++;
            }
        }
        free(text);
        sexp_doc_free(doc);
        if (rc == 2)
            break;
    }
    free(seen);
    arena_free(a);
    return rc;
}
