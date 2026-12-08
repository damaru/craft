#ifndef SC_SEMA_SCOPE_H
#define SC_SEMA_SCOPE_H

#include "hir.h"

HirScope *scope_new(Sema *, HirScope *parent, int kind);
HirDef   *scope_declare(HirScope *, HirDef *);
HirDef   *scope_lookup(const HirScope *, Sym name, uint32_t hyg, uint32_t seq_limit);
HirDef   *scope_member(const HirScope *members, Sym name);

#endif
