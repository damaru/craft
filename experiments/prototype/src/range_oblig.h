/* IN_RANGE obligations for literal indices into fixed-size arrays (M5). */
#ifndef SAFEC_RANGE_OBLIG_H
#define SAFEC_RANGE_OBLIG_H

#include <string.h>

#include "ast.h"
#include "oblig.h"

void range_register(Engine *e);
/* Adds the IN_RANGE obligations of one I_FN. Returns 0. */
int range_gen(Engine *e, const Node *fn, const char *file);

#endif
