#ifndef SAFEC_LOWER_H
#define SAFEC_LOWER_H

#include <stdio.h>

#include "ast.h"

/* Lowers a type-checked program to one C99 translation unit (spec Q32, spike-cat.md).
 * Returns a malloc'd NUL-terminated text, or NULL after reporting each construct
 * that cannot be lowered on err as FILE:LINE: lowering error: MSG. */
char *lower_program(const Node *prog, const char *file, Arena *ar, FILE *err);

#endif
