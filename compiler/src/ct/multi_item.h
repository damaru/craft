#ifndef SC_CT_MULTI_ITEM_H
#define SC_CT_MULTI_ITEM_H

/* Item-level expansion (e06).  A `comptime fn` called in item position may expand
 * to any number of items; they are built in source order in one scope. */

#include "base.h"
#include "syntax/ast.h"
#include "sema/hir.h"
#include "ct/hyg.h"

typedef struct CtVal CtVal;

typedef struct CtMulti {
    HirScope *scope;        /* the expansion's binding scope, a child of the caller */
    HirDefs items;          /* built in source order */
    HygId hyg;              /* fresh stamp for this expansion */
    Pos at;
} CtMulti;

int ct_multi_begin(Sema *, HirUnit *, HirScope *caller, OriginId, HirDef *macro, Pos at, CtMulti *);
int ct_multi_add(Sema *, CtMulti *, const Node *decl);
int ct_multi_expand(Sema *, CtMulti *, const CtVal *decl);

#endif
