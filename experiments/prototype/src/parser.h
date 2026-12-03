#ifndef SAFEC_PARSER_H
#define SAFEC_PARSER_H

#include <stddef.h>

#include "ast.h"

/* Returns the I_PROGRAM root for the source of file, or NULL with d filled in on a syntax error. */
Node *parse_program(const char *src, size_t len, const char *file, Arena *ar, Diag *d);

#endif
