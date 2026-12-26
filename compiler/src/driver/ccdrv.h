#ifndef SC_DRIVER_CCDRV_H
#define SC_DRIVER_CCDRV_H

#include "base.h"
#include "base/diag.h"
#include "driver/options.h"
#include "sema/tcfg.h"

typedef enum { CC_UNKNOWN, CC_GCC, CC_CLANG, CC_MSVC } CcFamily;

typedef struct { CcFamily fam; char *path, *name, *version; int major, minor; int flt_eval_method; char macro_hash[65]; } CcInfo;
typedef struct { int status; char *out, *err; size_t nerr; } CcRun;    /* status: exit code, 128+sig, or -1 */

bool cc_probe(const char *cc, CcInfo *out, Diags *d);
int cc_run(char *const argv[], CcRun *r);
int cc_run_stdin(char *const argv[], const char *in_buf, size_t in_len, CcRun *r);
const char *const *cc_fp_flags(const CcInfo *c, size_t *n);
const char *cc_refused(size_t argc, const char *const *argv);
bool cc_options(const TargetCfg *c, const Options *o, char ***argv, size_t *n, Diags *d);
bool cc_fp_relaxed(const CcInfo *c, int fp_mode, const char *const **flags, size_t *n, Diags *d);

#endif
