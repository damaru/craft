#ifndef SC_DRIVER_LINK_H
#define SC_DRIVER_LINK_H

#include "base.h"
#include "base/diag.h"
#include "build.h"
#include "sumry.h"
#include "sema/tcfg.h"

/* link.h */
typedef struct LinkSet { bool gc, thread, os, math; char *thread_name, *os_name; bool fell_back; } LinkSet;
bool link_set_compute(const Summary *const *units, size_t n, const char *entry, const TargetCfg *c, LinkSet *out);
/* The same set for an object-granular link: every function in a linked unit
   object contributes its direct binding uses, reachable or not. */
bool link_set_compute_objects(const Summary *const *units, size_t n, const char *entry, const TargetCfg *c, LinkSet *out);
char *link_init_source(const LinkSet *s);                          /* the C text of sc_program_init */
typedef struct LinkCtx { const BuildPlan *plan; const TargetCfg *cfg; const LinkSet *set; Diags *d; } LinkCtx;
typedef struct { const char *name; int (*run)(LinkCtx *c); } LinkCheck;      /* 0 ok */
extern const LinkCheck link_checks[];                              /* cnames, prelude (M6); coherence (M8h); proofdeps, gate (M7e) */

/* The program checks.  Each returns 0 when the check passes, 1 after
   reporting a failed check (E406) and 2 for an unreadable or malformed
   interface. */
int lchk_cnames(LinkCtx *c);
int lchk_prelude(LinkCtx *c);
int lchk_coh(LinkCtx *c);
int lchk_proofdeps(LinkCtx *c);
int lchk_gate(LinkCtx *c);

/* Run every row of link_checks[] in order; 0, 1 or 2 as above. */
int link_checks_run(const LinkCtx *c);

/* Link the program of PLAN: run the program checks, generate and compile
   sc_program_init, assemble the program objects before the libcraft
   archives (thread, GC, OS, math, trap, platform, mem), and invoke the C
   compiler as the linker.  OUT_PATH defaults to --out, then "a.out".
   Returns 0 on success, 1 when a program check fails (no executable is
   written), and 2 on an input, C compiler or linker failure. */
int link_run(const BuildRunCtx *ctx, const BuildPlan *plan, const LinkSet *set,
             const char *out_path);

#endif
