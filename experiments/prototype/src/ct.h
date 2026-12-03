#ifndef SAFEC_CT_H
#define SAFEC_CT_H

#include <stdio.h>

#include "ast.h"

typedef struct CtCfg {
    const char *const *incdirs;
    int nincdirs;
    unsigned long long fuel;
} CtCfg;

/* The compile-time phase (spec 2.2 step 3). Expands include, when, and compile-time calls
 * in prog, the parse of file. Returns the expanded program, or NULL after an error has been
 * reported on err. *steps receives the number of interpreter steps used. */
Node *ct_expand(Node *prog, const char *file, const CtCfg *cfg, Arena *ar, FILE *err,
                unsigned long long *steps);

#endif
