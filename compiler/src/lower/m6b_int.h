#ifndef SC_EMIT_M6B_INT_H
#define SC_EMIT_M6B_INT_H

/* Private seam for the lower emit sources. Later lower files include this
   header instead of defining their own view of the mangler state. */
#include "base.h"
#include "base/arena.h"
#include "lower/mangle.h"

#define MG_PREFIX "sc_"

struct Mangler {
    Arena *a;
    char *p;        /* encoding without the MG_PREFIX, arena-owned */
    size_t n, cap;
};

#endif
