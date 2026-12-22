#ifndef SC_DRIVER_SCI_M6_H
#define SC_DRIVER_SCI_M6_H

#include "base.h"
#include "arena.h"
#include "lower/cwriter.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/sexp.h"

/* Records of the lower C-side interface sections @layout and @cexports, kept
   in an arena for writers, readers and the build/link passes. */

typedef struct SciLayoutRec {
    unsigned id;
    LchkKind kind;
    uint64_t expect;
    const char *what;       /* type/target text for E408 */
    const char *c_expr;     /* the C expression the typedef checked */
} SciLayoutRec;

typedef struct SciCExportRec {
    const char *name;       /* the language item name */
    const char *kind;       /* fn, method, const, var, struct,... */
    const char *cname;      /* external C name */
    bool pub;               /* public definition */
    bool hidden;            /* hidden export with generated cname */
} SciCExportRec;

/* Collect the layout checks and external C names a unit defines, in
   declaration order. The arrays and strings are allocated in A. */
bool sci_layout_collect(const HirUnit *u, Arena *a,
                        SciLayoutRec **out, size_t *n);
bool sci_cexports_collect(Sema *s, const HirUnit *u, Arena *a,
                          SciCExportRec **out, size_t *n);

/* Parse a complete (@layout...) or (@cexports...) section form. Returns
   false on a malformed record (missing field, wrong kind, bad number). */
bool sci_layout_parse(const SexpNode *section, Arena *a,
                      SciLayoutRec **out, size_t *n);
bool sci_cexports_parse(const SexpNode *section, Arena *a,
                        SciCExportRec **out, size_t *n);

#endif
