#ifndef SC_PROOF_SCI_LAWS_H
#define SC_PROOF_SCI_LAWS_H

#include "base.h"
#include "arena.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/sexp.h"
#include "strbuf.h"

#define SCI_LAWS_TAG "@laws"

/* One law/obligation summary recorded in a unit's @laws.sci section. */
typedef struct SciLawRec {
    const char *name;
    const char *status;         /* "proved"|"proved-prelude"|"axiom"|"tested"|"assumed"|"runtime"|"failed" */
    const char **assumes;
    size_t nassumes;
} SciLawRec;

/* Per-unit @laws payload. */
typedef struct SciLawsData {
    const char *prelude_sha256; /* 64-hex string or NULL */
    const char *gate;           /* "assumed"|"tested"|"proved"|"proved-strict" or NULL */
    SciLawRec *laws;
    size_t nlaws;
} SciLawsData;

/* Attach per-unit @laws data to (s, u) before iface_write_atomic. */
bool sci_laws_set(Sema *s, const HirUnit *u, const SciLawsData *data);
void sci_laws_reset(Sema *s, const HirUnit *u);

/* Parse a complete (@laws...) S-expression section into OUT (allocated in A). */
bool sci_laws_parse(const SexpNode *section, Arena *a, SciLawsData *out);

/* Write a complete (@laws...) section (with trailing newline) to OUT. */
void sci_laws_write(const SciLawsData *data, Arena *a, Sb *out);

/* Register the @laws section with the resolver's interface registry. Idempotent. */
int sci_laws_register(void);

#endif
