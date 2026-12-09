#ifndef SC_SEMA_ADT_HOST_H
#define SC_SEMA_ADT_HOST_H

#include "sema/types.h"

/* The TyHost over resolved HIR declarations (M3b B08).  The returned pointer
   stays valid; the stored TyCtx is used for type substitution and name
   spelling, so it must outlive every query through the host. */
const TyHost *adt_host(TyCtx *tc);

#endif
