#ifndef SC_DRIVER_CMDS_H
#define SC_DRIVER_CMDS_H

#include "session.h"

typedef int (*CmdFn)(Session *s);                   /* returns the exit status 0/1/2 */
typedef struct { const char *name; CmdFn run; const char *help; } Cmd;

const Cmd *cmd_find(const char *name);              /* NULL if unknown */
const Cmd *cmd_next(const Cmd *prev);               /* iteration; NULL at the end */
int cmd_unimplemented(Session *s);                  /* "safec: error: NAME: not implemented", exit 2 */
int cmd_pipeline(Session *s);                       /* load files, run the Stage table, print; = pipeline_run */

#endif
