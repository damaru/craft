#ifndef SC_CHECK_CHECK_H
#define SC_CHECK_CHECK_H

/* borrowck checker entry points and side-table context (borrowck;
 * spec/borrow-checker.md §10). One function body is one `check_fn` call:
 * build the SIR (`sir_build_fn`), verify, then run the passes in the order
 * of the pipeline: diverge, moves, elab, registered passes (CP_AFTER_ELAB),
 * regions, conflict, registered passes (CP_AFTER_CONFLICT), unsafe, sendsync,
 * gcroots, registered passes (CP_AFTER_UNSAFE), facts_build, and the dumps.
 *
 * `CheckCx` carries the session and the context pointers of the earlier
 * milestones (`Sema`, `GenCtx`, `TyCtx`, diagnostics) plus the signature
 * cache `sigs` (`HirId` -> `SirSig`). `CheckOpts` mirrors the three output
 * flags `--dump-sir`, `--explain-drops` and `--dump-facts`.
 *
 * `check_fn` checks one top-level body and returns its `BodyFacts` when the
 * caller asks for them; `check_unit` fills a `SirUnit` (top-level bodies
 * plus their facts) and runs the unit-level checks; `sir_build_body` lowers
 * one body without the borrow passes (build, verify, moves, elab; with
 * diagnostics suppressed) for imported generic bodies. `stage_check` is the
 * `borrowck` Stage table entry; `borrowck_plugin` is the `SemaPlugin`
 * that installs the generics generic hooks (`check_register_gen_hooks`).
 * `check_register_pass` is the explicit pass registration of borrowck (none are
 * registered by borrowck itself).
 *
 * The pass entry points below each live in their own file; until a stage
 * lands, a `stub_*.c` file defines the pass as a no-op returning 0. A later
 * stage deletes the stub file and creates the real file with the same
 * function names. */

#include "base.h"
#include "diag.h"
#include "map.h"
#include "driver/session.h"
#include "sir/sir.h"
#include "own.h"
#include "facts.h"
#include "region.h"

struct Sema;                                            /* sema/sema.h, sema */
struct SemaPlugin;                                      /* sema/sema.h, sema */
struct GenCtx;                                          /* sema/generics.h, generics */
struct TyCtx;                                           /* sema/types.h, typeck */
typedef struct Type Type;                               /* sema/types.h, typeck */
struct HirDef;                                          /* sema/hir.h, sema */
struct HirUnit;                                         /* sema/hir.h, sema */

typedef struct { bool dump_sir, explain_drops, dump_facts, skip_unsafe; } CheckOpts;
typedef struct CheckCx { Session *s; struct Sema *sema; struct GenCtx *gen; struct TyCtx *tc; Diags *diags;
                         CheckOpts opt; Map *sigs; /* decl -> SirSig */ } CheckCx;
typedef int (*CheckPassFn)(CheckCx*, SirBody*);
typedef enum { CP_AFTER_ELAB, CP_AFTER_CONFLICT, CP_AFTER_UNSAFE } CheckPhase;
int  check_fn(CheckCx*, const struct HirDef *fn, BodyFacts **out);   /* builds, runs the passes in order */
int  check_unit(CheckCx*, const struct HirUnit*, SirUnit *out);     /* fills SirUnit (bodies + facts); unit_checks (e22); DK_TEST only when test_mode */
SirBody *sir_build_body(CheckCx*, const struct HirDef *fn);        /* build, verify, moves, elab; diagnostics suppressed (lower, imported generic bodies) */
void check_register_pass(const char *name, CheckPassFn, CheckPhase); /* explicit registration; none registered by borrowck */
extern const struct SemaPlugin borrowck_plugin;                    /* install(Sema*) creates CheckCx state, calls check_register_gen_hooks */
int  stage_check(Session*, FileId);                                /* the Stage table entry `borrowck` */
int  stage_check_hu(Session*, struct HirUnit*);                    /* check one imported unit directly */
const SirUnit *check_last_sir(void);                               /* last SirUnit produced by stage_check */
/* passes, one stub file each until its stage lands */
int diverge_run(CheckCx*, SirBody*);                               /* b17 */
int moves_run(CheckCx*, SirBody*, OwnInfo*);                       /* b10 */
int elab_run(CheckCx*, SirBody*, OwnInfo*);                        /* b14 */
int regions_run(CheckCx*, SirBody*, RegionCx*, LoanFlow*);         /* e13 */
int conflict_run(CheckCx*, SirBody*, const RegionCx*, const LoanFlow*);  /* e15 */
int unsafe_run(CheckCx*, const SirBody*);                          /*  */
int sendsync_run(CheckCx*, const SirBody*);                        /* E304 at IN_TASK_START calls */
bool sendsync_is_send(CheckCx*, const Type*, const char **reason);  /* ; for conc; reason: static text naming the offending component */
bool sendsync_is_sync(CheckCx*, const Type*, const char **reason);  /*  */
void check_register_gen_hooks(CheckCx*);                           /* gen_set_hooks(cx->gen = gen_ctx(cx->sema), &{send_sync}) at session init; generics has no outlives hook (dyn obligations are read by e12) */
int gcroots_run(CheckCx*, const SirBody*);                         /*  */
BodyFacts *facts_build(CheckCx*, const SirBody*, const OwnInfo*, const LoanFlow*);  /* , e21 */
int unit_checks(CheckCx*, const struct HirUnit*);                  /* e22: Sync of top-level const, Q154 E300 over generics sat_pairs */
void explain_drops(FILE*, const SirBody*);                         /* b18 */

#endif
