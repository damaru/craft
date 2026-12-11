#ifndef SC_CT_EMBED_H
#define SC_CT_EMBED_H

#include "base.h"
#include "srcmap.h"
#include "sema/hir.h"

/* One embedded file.  The bytes are never stored here: a later pass
 * re-reads the file through the sandbox and checks `sha`. */
struct EmbedRec {
    int root_kind;              /* 0 unit dir, 1..nincdirs include roots, then --embed-allow */
    const char *rel;            /* path relative to the resolved root */
    uint64_t len;
    char sha[65];
};

/* Search roots in resolution order, matching EmbedRec.root_kind. */
typedef struct SbRoots {
    const char *base;           /* directory of the including unit, may be NULL */
    const char **inc; uint32_t ninc;
    const char **allow; uint32_t nallow;
} SbRoots;

typedef struct SbFile {
    char *data;                 /* malloc'd bytes, caller frees */
    uint64_t len;
    int root_kind;
    const char *rel;            /* arena-owned, relative to the root */
} SbFile;

/* Resolves `path`, enforces the roots and `max`, and reads it.  Returns 0
 * and fills `out`; otherwise reports E610-E613 and returns 1.  `who` names
 * the intrinsic in the diagnostic ("embed" or "embed_str"). */
int  sb_read(Sema *, const SbRoots *, const char *path, uint64_t max, Pos at,
             const char *who, SbFile *out);

/* Reads `path` for the unit `u`, records an EmbedRec on success, and yields
 * a CV_BYTES value, or a CV_STR for `as_str` (which also requires UTF-8). */
int  ct_embed(Sema *, HirUnit *u, const char *path, bool as_str, Pos at, struct CtVal **out);

void ct_register_embed(void);

#endif
