#ifndef SC_SEMA_CINCLUDE_H
#define SC_SEMA_CINCLUDE_H

#include "base.h"
#include "hir.h"
#include "sema.h"

typedef struct CincRec { const char *name; bool quoted; int root_kind; const char *rel; char sha[65]; char macros[65]; const char *cc; } CincRec;
typedef struct CincResult { HirDefs defs; HirDefs skipped_prelude; Sym *untranslated; const char **untranslated_hdr; uint32_t nuntr;
                            char macro_hash[65]; const char *cc_id; } CincResult;

/* One name the translator refused, as the resolver needs it for the use-site
   error (Q67): the header it came from and whether it was a macro. */
typedef struct CincUse { Sym name; const char *hdr; bool macro; } CincUse;

/* One `cinclude`d header translated for a unit (M2g g01).  `defs` are the
   declarations an unqualified `cinclude` brings into scope, `skipped` the
   prelude-name skips (Q86) that only a qualified `use c = cinclude(...)`
   reaches through `mod`; `untr` is the refused list the use-site error
   reports from; `res` keeps the translation result for the record. */
typedef struct CincXlate {
    const char *name; bool quoted; const char *real;
    bool translated;
    HirDefs defs; HirDefs skipped;
    CincUse *untr; uint32_t nuntr;
    CincResult res;
    Module *mod;
    bool declared;
} CincXlate;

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

/* True when `name` is a prelude name an unqualified `cinclude` may not bring
   into scope (Q86): reserved, a prelude primitive, or declared by the loaded
   prelude.  The same partition `cinclude_translate` applies (M2g g01). */
bool cinclude_prelude_name(Sema *, Sym name);

/* SHA-256 of the predefined C macro set under the cinclude flags, for a
   header the compiler-provided C99 table answers and no translation runs
   (Q73, Q158).  Fills `out` and, when given, the C compiler identity text
   `*cc_id`; returns 0.  On a preprocessor failure it returns 1 and leaves
   both empty without a diagnostic: the table path does not require a C
   compiler. */
int cinclude_macro_hash(Sema *, const SemaOpts *, char out[65], const char **cc_id);

/* The unit's refused C name `name` from a `cinclude`d header, if any, with
   its header and whether it was a macro.  Used for the use-site error (Q67). */
bool cinclude_untranslated(const HirUnit *, Sym name, const char **hdr, bool *macro);
/* The same lookup over one translated header, for a qualified name
   (`use c = cinclude(...)`, then `c.NAME`): the qualifier's module carries
   the translation. */
bool cinclude_xlate_untranslated(const CincXlate *, Sym name, const char **hdr, bool *macro);

#endif
