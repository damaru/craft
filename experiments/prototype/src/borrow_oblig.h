/* Borrow rules as obligation generators (M5). The rules of src/borrowck.c (Stage 1) restated as
 * predicates of the obligation engine. borrow_register installs the discharge and report
 * procedures of OWNER_LIVE, BORROW_LIVE, NO_CONFLICT and SHARED_WRITE; these are the only
 * places where borrow semantics live. */
#ifndef SAFEC_BORROW_OBLIG_H
#define SAFEC_BORROW_OBLIG_H

#include "ast.h"
#include "oblig.h"

void borrow_register(Engine *e);

/* Adds the obligations of one I_FN with a body. Returns the number of input errors (names,
 * constructs outside the M5 borrow subset); each is printed to stderr. */
int borrow_gen(Engine *e, Arena *ar, const Node *prog, const Node *fn, const char *file);

#endif
