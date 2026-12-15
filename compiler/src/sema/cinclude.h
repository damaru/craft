#ifndef SC_SEMA_CINCLUDE_H
#define SC_SEMA_CINCLUDE_H

#include "base.h"
#include "hir.h"
#include "sema.h"

typedef struct CincRec { const char *name; bool quoted; int root_kind; const char *rel; char sha[65]; char macros[65]; } CincRec;
typedef struct CincResult { HirDefs defs; HirDefs skipped_prelude; Sym *untranslated; const char **untranslated_hdr; uint32_t nuntr;
                            char macro_hash[65]; const char *cc_id; } CincResult;

int cinclude_translate(Sema *, const char *real, const char *name, bool quoted, const SemaOpts *, CincResult *out, Pos at);
/* Fills the unit's cinclude record (Q65, Q158) from a translated header: the
   root kind the header was found through (0 the including unit's directory,
   1 an -I directory, 2 the std directory, -1 one only the C compiler can
   find), the path relative to that root, the header's SHA-256 and the
   predefined-macro-set hash from `res` (NULL for an empty one).  `unit_dir`
   is the directory of the including unit, or NULL.  The strings are
   arena-owned.  Added by M2f f11: CincRec is in this header but nothing else
   knows the search roots and the file hash. */
void cinclude_fill_rec(Sema *, const SemaOpts *, const char *unit_dir, const char *real,
                       const char *name, bool quoted, const CincResult *, CincRec *rec);

#endif
