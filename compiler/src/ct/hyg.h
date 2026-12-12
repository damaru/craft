#ifndef SC_CT_HYG_H
#define SC_CT_HYG_H

#include "base.h"
#include "syntax/ast.h"
#include "sema/hir.h"

typedef uint32_t HygId;
typedef struct HygEntry { OriginId org; HirDef *macro; HirScope *defscope; Pos root_pos; uint32_t serial; } HygEntry;

HygId hyg_new(Sema *, OriginId, HirDef *macro, HirScope *defscope, Pos root_pos);
const HygEntry *hyg_get(const Sema *, HygId);
HygId hyg_of(Sema *, const Node *);
HygId hyg_of_origin(const Sema *, OriginId org);

#endif
