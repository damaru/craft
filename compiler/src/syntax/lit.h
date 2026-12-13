#ifndef SC_SYNTAX_LIT_H
#define SC_SYNTAX_LIT_H

#include "base.h"
#include "ast.h"

/* The integer range check is not here: the lexer marks a literal that
 * exceeds u64 with TF_BIGINT, lit_node turns that into NF_OVERFLOW, and sema
 * reports E313 from the typed literal (sema/lit.c).  Helpers that computed
 * "does it fit in N bits" used to live here with no caller at all, and the
 * dead code is what let the original out-of-range bug hide (SY-H1). */
double lit_float_value(const Ast *ast, const Node *n);            /* strtod of the source text; locale-free */
size_t lit_escape(FILE *out, const char *bytes, size_t n);        /* printable escaped form, used by dumps and diagnostics */

#endif
