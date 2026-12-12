#ifndef SC_CT_TOKEN_INT_H
#define SC_CT_TOKEN_INT_H

/* Internal token-value interface (e01).  The public surface of a token value
 * is the CtVal model in value.h; the helpers below read and build that model.
 * This header exists because value.h is owned outside M2d and no other owned
 * header declares these entry points (e11, e20 and e22 call them). */
#include "base.h"
#include "strbuf.h"
#include "syntax/ast.h"
#include "syntax/parser.h"
#include "ct_int.h"

/* The refined category of spec/lib/meta.md §5.8 (TokenKind).  The values are
 * the declaration order of that enum; e11 maps them to enum variants. */
typedef enum CtTokKind {
    CTK_IDENT, CTK_LITERAL, CTK_KEYWORD, CTK_PUNCT, CTK_GROUP,
    CTK_EXPR, CTK_STMT, CTK_DECL, CTK_TYPE, CTK_PATTERN, CTK_BLOCK
} CtTokKind;

/* Builds a token value from a lexer run and its category.  NODE may be NULL
 * for an unparsed token run; T is the token span (no TK_EOF needed, but any
 * trailing one is ignored). */
CtVal *ct_tok_new(CtCtx *cx, const Node *node, TokSlice t, int cat, uint32_t hyg, Pos pos);

/* The category an argument's syntax has when its parameter is a bare `token`
 * (no refinement to read it from): a name the caller wrote is PC_IDENT, a
 * brace block is PC_BLOCK, and everything else is the neutral PC_EXPR.  Both
 * argument boundaries (expand_call.c bind_args and interp_call.c make_arg)
 * use it so `meta.category(e)` reports what the caller wrote instead of the
 * neutral default.  NULL (a missing argument) is PC_EXPR. */
int  ct_arg_cat(const Node *arg);

bool ct_tok_is(const CtVal *v);                          /* v is a CV_TOKEN value */
int  ct_tok_cat(const CtVal *v);                         /* ParseCat stored with the value */
int  ct_tok_lexkind(const CtVal *v);                     /* TokKind of a sole token, TK_EOF if none */
int  ct_tok_kind(const CtVal *v);                        /* CtTokKind, total */
uint32_t ct_tok_nchild(const CtVal *v);                  /* immediate elements, delimiters excluded */
CtVal *ct_tok_child(CtCtx *cx, const CtVal *v, uint32_t i);   /* NULL when out of range */

/* Range of the elements of a token run: a run that is exactly one delimited
 * group yields its body, delimiters excluded; anything else is the whole run.
 * Shared with the sequence-splice machinery, which reads a spliced value that
 * is one group (`quote { ... }`) as the group's contents. */
void ct_tok_body_range(const Token *v, uint32_t n, uint32_t *lo, uint32_t *hi);

/* Renders the token run with the spacing rules of the lexer (one space where
 * TF_SPACE_BEFORE is set, plus a separator where two tokens would otherwise
 * lex as one).  Re-emitting a token tree yields compilable source. */
void ct_tok_text(Sb *out, const Ast *ast, const CtVal *v);

#endif
