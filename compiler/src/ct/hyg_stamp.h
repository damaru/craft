#ifndef SC_CT_HYG_STAMP_H
#define SC_CT_HYG_STAMP_H

#include "hyg.h"

/* Expansion stamps and the binding rules of language.md §3.5. */

uint32_t hyg_key(Sema *, const Node *n);
HirDef  *hyg_declare(Sema *, HirScope *, HirDef *, const Node *decl, bool item);
HirDef  *hyg_lookup_binder(const HirScope *, Sym name, uint32_t hyg, uint32_t seq_limit);
HirDef  *hyg_lookup_defsite(Sema *, uint32_t hyg, Sym name, uint32_t seq_limit);
HirDef  *hyg_resolve_ref(Sema *, HirScope *, const Node *ref, uint32_t seq_limit);
HirDef  *hyg_lookup_use(Sema *, const HirScope *, Sym name, uint32_t hyg, uint32_t seq_limit);
HirUnit *hyg_defsite_unit(const Sema *, const Node *n);

const Node *hyg_ident_node(Sema *, Sym name, Pos call);
bool        hyg_ident_ok(const char *p, size_t n);

#endif
