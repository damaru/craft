#ifndef SC_SEMA_RESOLVE_H
#define SC_SEMA_RESOLVE_H

#include "hir.h"

typedef struct ResolvedPath { HirDef *def; HirDef *via_alias; HirDef *base; uint32_t used; uint32_t kind; } ResolvedPath;

int  resolve_path(Sema *, HirScope *, uint32_t seq, const Node *path, ResolvedPath *out);
HirDef *res_assoc(Sema *, const HirTy *head, Sym name);
HirDef *resolve_ctor_member(Sema *, Sym ctor_name, Sym name);
int resolve_member(Sema *, HirDef *base, Sym name, Pos at, ResolvedPath *out);
int  unit_process(Sema *, HirUnit *);
HirTy   *hir_type(Sema *, HirScope *, const Node *);
HirExpr *hir_expr(Sema *, HirScope *, uint32_t seq, const Node *);
HirBlock *hir_block(Sema *, HirScope *, const Node *);
HirPat  *hir_pat(Sema *, HirScope *, const Node *);
HirPat  *hir_pat_match(Sema *, HirScope *, const Node *);
void   hir_items(Sema *, HirUnit *, const Node *const *items, uint32_t n);
HirDef *hir_item(Sema *, HirScope *, const Node *);

/* pragma.c (b02): placement, duplicate and argument checks, E205-E208. */
int pragma_file(Sema *, HirUnit *, const Node *pragma);
int resolve_import(Sema *, HirUnit *, const Node *import);
int pragma_item(Sema *, HirDef *, const Node *pragma);
HirDef *hir_fn(Sema *, HirScope *, const Node *);
HirStmt *hir_stmt(Sema *, HirScope *, const Node *);

#endif
