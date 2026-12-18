#ifndef SC_DRIVER_BUILD_H
#define SC_DRIVER_BUILD_H

#include "base.h"

/* The build plan: the unit closure, its topological order and the staleness
   of each unit.  The representation belongs to build_plan.c; the link checks
   and the build report only hold a pointer to it. */
typedef struct BuildPlan BuildPlan;

#endif
