#ifndef SC_SEMA_MODULES_H
#define SC_SEMA_MODULES_H

#include "hir.h"

typedef struct ModFind { const char *path, *real, *root, *rel; const char **tried; uint32_t ntried; bool sys; } ModFind;

int     modules_find(Sema *, FileId from, const char *name, int form, bool is_c, Pos at, ModFind *out);
Module *modules_load(Sema *, const ModFind *, Pos at);
int     modules_import(Sema *, HirUnit *, Module *, Sym alias, bool cinc, Pos at);
bool    unit_is_compiler_provided(const HirUnit *);
bool    unit_in_std_dir(const HirUnit *);
bool    unit_imports(const HirUnit *from, const HirUnit *to);
HirUnit *hir_item_unit(const HirDef *);

#endif
