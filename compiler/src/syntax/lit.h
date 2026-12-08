#ifndef SC_SYNTAX_LIT_H
#define SC_SYNTAX_LIT_H

#include "base.h"
#include "ast.h"

bool lit_int_fits(const Node *n, unsigned bits, bool is_signed);   /* value 0..2^bits-1 (unsigned) or 0..2^(bits-1)-1 (signed) */
bool lit_int_fits_neg(const Node *n, unsigned bits);              /* literal under unary '-': up to 2^(bits-1) (Q83) */
double lit_float_value(const Ast *ast, const Node *n);            /* strtod of the source text; locale-free */
size_t lit_escape(FILE *out, const char *bytes, size_t n);        /* printable escaped form, used by dumps and diagnostics */

#endif
