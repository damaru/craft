#ifndef SC_SEMA_CINCLUDE_H
#define SC_SEMA_CINCLUDE_H

#include "base.h"
#include "hir.h"
#include "sema.h"

typedef struct CincRec { const char *name; bool quoted; int root_kind; const char *rel; char sha[65]; char macros[65]; } CincRec;
typedef struct CincResult { HirDefs defs; HirDefs skipped_prelude; Sym *untranslated; const char **untranslated_hdr; uint32_t nuntr;
                            char macro_hash[65]; const char *cc_id; } CincResult;

int cinclude_translate(Sema *, const char *real, const char *name, bool quoted, const SemaOpts *, CincResult *out, Pos at);

#endif
