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
char *link_init_source(const LinkSet *s);                          /* the C text of sc_program_init */
typedef struct LinkCtx { const BuildPlan *plan; const TargetCfg *cfg; const LinkSet *set; Diags *d; } LinkCtx;
typedef struct { const char *name; int (*run)(LinkCtx *c); } LinkCheck;      /* 0 ok */
extern const LinkCheck link_checks[];                              /* cnames, prelude (M6); coherence (M8h); proofdeps, gate (M7e) */

#endif
