#ifndef SC_SEMA_AST_VIEW_H
#define SC_SEMA_AST_VIEW_H

#include "base.h"
#include "syntax/ast.h"

/* One named accessor per AST slot sema reads, over the parser's ast.h. */
bool node_is_item(const Node *n);

static inline const Node *node_a(const Node *n) { return n->a; }
static inline const Node *node_b(const Node *n) { return n->b; }
static inline const Node *node_c(const Node *n) { return n->c; }
static inline const Node *node_d(const Node *n) { return n->d; }
static inline const Node *node_e(const Node *n) { return n->e; }
static inline NodeList node_list(const Node *n) { return n->list; }
static inline NodeList node_list2(const Node *n) { return n->list2; }
static inline Sym node_sym(const Node *n) { return n->name; }

static inline const Node *fn_params(const Node *n) { return n->list.v ? n->list.v[0] : NULL; }
static inline NodeList fn_params_list(const Node *n) { return n->list; }
static inline const Node *fn_result(const Node *n) { return n->b; }
static inline const Node *fn_body(const Node *n) { return n->c; }
static inline const Node *fn_head(const Node *n) { return n->a; }
static inline Sym fn_name(const Node *n) { return n->name; }

static inline const Node *import_path(const Node *n) { return n->a; }
static inline const Node *when_cond(const Node *n) { return n->a; }
static inline const Node *when_then(const Node *n) { return n->b; }
static inline const Node *when_else(const Node *n) { return n->c; }
static inline const Node *block_tail(const Node *n) { return n->a; }
static inline NodeList block_stmts(const Node *n) { return n->list; }
static inline const Node *path_segments(const Node *n) { return n->list.v ? n->list.v[0] : NULL; }
static inline NodeList path_segment_list(const Node *n) { return n->list; }
static inline const Node *dot_base(const Node *n) { return n->a; }
static inline Sym dot_name(const Node *n) { return n->name; }
static inline const Node *call_callee(const Node *n) { return n->a; }
static inline NodeList call_args(const Node *n) { return n->list; }
static inline const Node *ty_head(const Node *n) { return n->a; }
static inline NodeList ty_args(const Node *n) { return n->list; }
static inline const Node *struct_lit_type(const Node *n) { return n->a; }
static inline NodeList struct_lit_inits(const Node *n) { return n->list; }
static inline NodeList item_list(const Node *n) { return n->list; }
static inline NodeList pragmas(const Node *n) { return n->pragmas; }

#endif
