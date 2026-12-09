#ifndef SC_SEMA_INFER_INT_H
#define SC_SEMA_INFER_INT_H

#include "sema/infer.h"

/* The single definition of Infer, shared by infer.c (the engine) and
   unify.c (the unifier).  `tc` and `d` are read directly by both; everything
   the engine owns lives in `st`. */
typedef struct InferHandler {
    ObHandler fn;
    void *user;
} InferHandler;

typedef struct InferState {
    Oblig *obs;                    /* deferred obligations */
    size_t nobs, cap;
    const Type **vars;             /* every variable made by infer_fresh */
    size_t nvars, vcap;
    InferHandler handlers[OB_USER + 1];
} InferState;

struct Infer {
    TyCtx *tc;
    Diags *d;
    InferState st;
};

#endif
