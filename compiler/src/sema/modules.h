#ifndef SC_SEMA_MODULES_H
#define SC_SEMA_MODULES_H

#include "hir.h"

typedef struct ModFind { const char *path, *real, *root, *rel; const char **tried; uint32_t ntried; bool sys; } ModFind;

/* The search roots a unit or a C header is looked up through, in the order
   of spec/language.md §3.3 (Q2, Q157).  The same table serves `include`
   (SafeC units) and `cinclude` (C headers); a header only the C compiler can
   resolve is MOD_ROOT_CC and is left to cinclude_translate.

     0  MOD_ROOT_FILE     the importing unit's own directory (quoted form only)
     1  MOD_ROOT_INCLUDE  each -I directory, in command-line order
     2  MOD_ROOT_STD      the toolchain std directory
    -1  MOD_ROOT_CC       not a SafeC search root (C headers only) */
enum { MOD_ROOT_CC = -1, MOD_ROOT_FILE = 0, MOD_ROOT_INCLUDE = 1, MOD_ROOT_STD = 2 };

/* One search of the root table.  `root_kind` is the root's index (one of the
   MOD_ROOT_* values) and `rel` the path relative to that root - the name as
   written, except that the `std/NAME` spelling under the std root is `NAME`
   relative to std_dir.  The strings are arena-owned.  A record that keeps the
   root kind and `rel` can be re-resolved through `modules_search` and
   reproduces the same file (g03, `stale.c`); `tried` lists the directories
   that were searched on a miss. */
typedef struct ModSearch {
    const char *path, *real, *root, *rel;
    int root_kind;
    const char **tried; uint32_t ntried;
} ModSearch;

/* Search NAME from FROM_DIR (the importing unit's directory, or NULL) in the
   root table.  FORM is 1 for the quoted form (`"x"`) and 0 for the bare form
   (`x`); the bare form skips the unit directory.  Returns 0 on a hit, -1 on a
   miss with `out->root_kind = MOD_ROOT_CC` and `out->tried` filled. */
int     modules_search(Sema *, const char *from_dir, const char *name, int form,
                       ModSearch *out);

int     modules_find(Sema *, FileId from, const char *name, int form, bool is_c, Pos at, ModFind *out);
Module *modules_load(Sema *, const ModFind *, Pos at);
int     modules_import(Sema *, HirUnit *, Module *, Sym alias, bool cinc, Pos at);
bool    unit_is_compiler_provided(const HirUnit *);
bool    unit_in_std_dir(const HirUnit *);
bool    mod_path_is_toolchain(Sema *, const char *);
bool    unit_imports(const HirUnit *from, const HirUnit *to);
HirUnit *hir_item_unit(const HirDef *);

/* The search-root-relative path `file()` reports (open question 19, Q153):
   the path relative to the root the unit was found through — the -I or std
   directory of a module found through one, the importing unit's directory of
   a module found beside it, and the directory of the file itself for the main
   file given on the command line.  Never absolute, `/` separators.  Returns an
   arena-owned string ("" when unknown). */
const char *modules_file_path(Sema *, const Module *);
const char *modules_file_path_of(Sema *, FileId);

#endif
