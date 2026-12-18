#ifndef SC_DRIVER_REPORT_H
#define SC_DRIVER_REPORT_H

#include "base.h"
#include "ccdrv.h"
#include "link.h"
#include "options.h"
#include "paths.h"
#include "sema/tcfg.h"

struct HirUnit;
struct Sema;

/* Inputs of the build report (`--report`, `--report=FILE`).  The writer itself
   lives in report.c; this structure is the only interface it needs. */
typedef struct ReportCtx {
    const Options *opt;
    const TargetCfg *cfg;
    const CcInfo *cc;                 /* NULL when no compiler was probed */
    const Paths *paths;
    const LinkSet *set;               /* NULL when no link set was computed */
    const struct HirUnit *const *units;
    const char *const *unit_names;
    size_t nunits;
    struct Sema *sema;                /* for interned names, may be NULL */
} ReportCtx;

/* Write the build report to OUT.  Deterministic: the same inputs produce the
   same bytes.  Returns 0, or 2 for a missing argument. */
int report_write(const ReportCtx *ctx, FILE *out);

/* Honour opt->report and opt->report_file: write to the named file, else to
   stdout, and do nothing when neither was asked for.  Returns 0, or 2 when
   the report cannot be written or would corrupt a --json stream. */
int report_emit(const ReportCtx *ctx);

#endif
