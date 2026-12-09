#ifndef SC_SEMA_HIR_INT_H
#define SC_SEMA_HIR_INT_H

/* Internal builder seam between hir_build_ty.c, hir_build_expr.c, hir_build_stmt.c
   and hir_build_item.c.  Only those files include it; hir.h stays the public
   definition of the HIR. */

#include "hir.h"
#include "scope.h"
#include "syntax/ast.h"

HirTy  *hir_type(Sema *, HirScope *, const Node *);
HirExpr *hir_expr(Sema *, HirScope *, uint32_t seq, const Node *);

#endif
