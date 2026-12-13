#ifndef SC_DRIVER_CMDS_H
#define SC_DRIVER_CMDS_H
#include "sema/tcfg.h"
#include "session.h"

typedef int (*CmdFn)(Session *s);                   /* returns the exit status 0/1/2 */
typedef struct { const char *name; CmdFn run; const char *help; } Cmd;

const Cmd *cmd_find(const char *name);              /* NULL if unknown */
const Cmd *cmd_next(const Cmd *prev);               /* iteration; NULL at the end */
int cmd_unimplemented(Session *s);                  /* "safec: error: NAME: not implemented", exit 2 */
int cmd_pipeline(Session *s);                       /* load files, run the Stage table, print; = pipeline_run */
/* The target configuration a command hands to `SemaOpts.tcfg`, built here and
   nowhere else: `tcfg_text` is hashed into every interface (SW_CFG), so a
   command that builds its own config and forgets a field judges the same
   source against a different hash.  Returns 0, or 2 after printing the
   diagnostic for an option it cannot honour. */
int cmd_target_cfg(const Options *o, TargetCfg *tcfg);
/* Validate the C-compiler flags the language refuses (E409) from every
   source a flag can come from, for the commands that accept --cc-flag.
   Returns 0, or 2 after printing the diagnostic. */
int cmd_cc_flags_check(Session *s, const TargetCfg *tcfg);

#endif
