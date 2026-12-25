#ifndef SC_DRIVER_BUILD_H
#define SC_DRIVER_BUILD_H

#include "base.h"
#include "base/arena.h"
#include "base/diag.h"
#include "driver/ccdrv.h"
#include "driver/options.h"
#include "driver/paths.h"

/* The build plan: the unit closure, its topological order and the staleness
   of each unit. The representation belongs to build_plan.c; the link checks
   and the build report only hold a pointer to it. */
typedef struct BuildPlan BuildPlan;

typedef enum BuildUnitState {
    BUILD_UNIT_CURRENT = 0,     /* interface is current: nothing to rebuild */
    BUILD_UNIT_REBUILD,         /* missing or stale, with source to rebuild it */
    BUILD_UNIT_UNREBUILDABLE    /* stale or mismatched, with no source */
} BuildUnitState;

struct Sema;

/* Compute the import closure of MAIN_PATH and its topological order
   (dependencies before importers). Staleness is the resolver's decision through
   `sci_stale`/`StaleWhy`, propagated along the import graph. Reports E404
   for a stale unit under --no-rebuild, E406 for an unrebuildable unit whose
   configuration or dependency changed, and E200 for an unresolved import.
   Returns NULL when an error was reported or MAIN_PATH cannot be read. */
BuildPlan *build_plan_new(struct Sema *s, const char *main_path);
/* A plan over interfaces named directly on a link command line (no source
   closure); the link checks read the same accessors. */
BuildPlan *build_plan_from_ifaces(const char *const *paths, size_t n);
void build_plan_free(BuildPlan *p);

size_t build_plan_count(const BuildPlan *p);
const char *build_plan_source(const BuildPlan *p, size_t i);   /* source path (may not exist) */
const char *build_plan_iface(const BuildPlan *p, size_t i);    /* interface path */
const char *build_plan_rel(const BuildPlan *p, size_t i);      /* unit display/relative path */
const char *build_plan_name(const BuildPlan *p, size_t i);     /* unique output stem */
int build_plan_state(const BuildPlan *p, size_t i);            /* BuildUnitState */
bool build_plan_has_source(const BuildPlan *p, size_t i);
bool build_plan_skip(const BuildPlan *p, size_t i);
bool build_plan_provided(const BuildPlan *p, size_t i);
int build_plan_why(const BuildPlan *p, size_t i);              /* StaleWhy.reason, 0 if current */
const char *build_plan_why_what(const BuildPlan *p, size_t i);
bool build_plan_propagated(const BuildPlan *p, size_t i);      /* stale through an import */
size_t build_plan_ndeps(const BuildPlan *p, size_t i);          /* direct imports in the plan */
long build_plan_dep(const BuildPlan *p, size_t i, size_t k);    /* dependency order index, or -1 */

/* Compile one unit and run the C compiler on it. Each unit gets its own
   Session and is handed to the lowering stage's unit_compile; the generated C is compiled
   with `cc -c` into the --out-dir layout. A relaxed unit's FILE.c gets
   cc_fp_relaxed flags and its FILE.strict.c the strict flags (Q203). */
struct Summary;
typedef struct BuildSummaries {
    Arena *a;
    const struct Summary **v;
    size_t n, cap;
} BuildSummaries;

typedef struct BuildRunCtx {
    const Options *opt;
    const struct TargetCfg *cfg;
    const CcInfo *cc;
    const Paths *paths;
    Diags *diags;
    BuildSummaries *collect;
} BuildRunCtx;

typedef struct BuildArtifact {
    char *c_path;
    char *strict_c_path;
    char *obj_path;
    char *strict_obj_path;
} BuildArtifact;

void build_artifact_free(BuildArtifact *a);
char *build_out_dir(const Options *opt);
char *build_unit_path(const Options *opt, const char *unit_name, const char *ext);

int build_run_cc_file(const BuildRunCtx *ctx, const char *c_path,
                      const char *obj_path, int fp_mode);
int build_run_unit(const BuildRunCtx *ctx, const char *src_path,
                   const char *unit_name, BuildArtifact *out);
int build_run_unit_rel(const BuildRunCtx *ctx, const char *src_path,
                       const char *unit_name, const char *unit_rel,
                       BuildArtifact *out);
int build_run_plan(const BuildRunCtx *ctx, const BuildPlan *plan);

#endif
