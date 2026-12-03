#ifndef SAFEC_OBCHECK_H
#define SAFEC_OBCHECK_H

#include <stdio.h>

#include "ast.h"

/* Checks the obligations of a parsed program (M5). Returns 0 when all hold, 1 when some fail,
 * 2 on input errors outside the subset. Results go to out (holds, when verbose) and err (failures).
 * A successful run prints nothing unless verbose is set (spec: silent on success). */
int obcheck_run(const Node *prog, const char *file, Arena *ar, int verbose, FILE *out, FILE *err);

#endif
