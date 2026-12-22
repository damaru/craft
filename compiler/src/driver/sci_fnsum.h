#ifndef SC_DRIVER_SCI_FNSUM_H
#define SC_DRIVER_SCI_FNSUM_H

#include "base.h"
#include "base/diag.h"
#include "driver/sumry.h"
#include "arena.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/sexp.h"
#include "strbuf.h"

/* One per-function @fnsum record. `bits` is the direct capability bitmask
   over Cap (`1u << CAP_*`); the full 32-bit field is kept so later
   capabilities use the same on-disk record without a format change. Callees
   are C names in edge order. */
typedef struct SciFnsumRec {
    const char *cname;
    uint32_t bits;
    const char **callees;
    size_t ncallees;
} SciFnsumRec;

/* Attach or merge a summary for `u` in `s`'s arena. A second record with the
   same cname merges its bits and appends new callees, preserving the order
   of the first mention. */
bool sci_fnsum_add(Sema *s, const HirUnit *u, const SciFnsumRec *rec);
void sci_fnsum_reset(Sema *s, const HirUnit *u);

/* Parse a complete (@fnsum...) section form; the records and strings are
   allocated in A. Returns false on a malformed record. */
bool sci_fnsum_parse(const SexpNode *section, Arena *a,
                     SciFnsumRec **out, size_t *n);

/* Write a complete (@fnsum...) section, including its newline, to OUT.
   Nothing is written when N is zero. */
void sci_fnsum_write(const SciFnsumRec *recs, size_t n, Arena *a, Sb *out);

/* Register the @fnsum section with the resolver's registry. Idempotent. */
int sci_fnsum_register(void);

/* Parse the `@fnsum` section of one interface file into OUT. A missing
   file or a unit with no summary yields an empty summary; malformed data is
   returned as false with a diagnostic in D. */
bool summary_from_iface(Sema *sema, Arena *a, const char *path,
                        Summary **out, Diags *d);

#endif
