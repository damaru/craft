#ifndef SC_DRIVER_PROOF_HOOK_H
#define SC_DRIVER_PROOF_HOOK_H

#include "base.h"
#include "driver/options.h"
#include "driver/session.h"
#include "sema/hir.h"
#include "sema/sema.h"
#include "sema/tcfg.h"

/* Driver hook for proof proofs/contracts (opt-in via proof CLI flags). */

bool proof_hook_requested(const Options *o);
int  proof_hook_run(Session *s, Sema *sema, const HirUnit *u, const TargetCfg *tcfg);

#endif
