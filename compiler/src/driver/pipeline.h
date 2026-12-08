#ifndef SC_DRIVER_PIPELINE_H
#define SC_DRIVER_PIPELINE_H

#include "session.h"

typedef int (*StageFn)(Session *s, FileId root);     /* 0 continue, non-zero stop (diagnostics already added) */
typedef struct { const char *name; StageFn run; } Stage;   /* the table ends with { NULL, NULL } */

int pipeline_run(Session *s);               /* load, inject, run stages per file, print diagnostics; returns exit status 0/1/2 */

#endif
