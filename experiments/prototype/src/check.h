#ifndef SAFEC_CHECK_H
#define SAFEC_CHECK_H

#include <stdio.h>

#include "ast.h"

/* Type-checks a parsed program. Each error goes to err as FILE:LINE: type error: MSG.
 * Returns the number of errors. */
int check_program(const Node *prog, const char *file, Arena *ar, FILE *err);

#endif
