#ifndef SC_DRIVER_CCINV_H
#define SC_DRIVER_CCINV_H

#include "base.h"
#include "base/diag.h"
#include "ccdrv.h"
#include "options.h"
#include "paths.h"
#include "sema/tcfg.h"

/* One ready-to-run C compiler command line. `argv` has `argc` arguments and
   is NULL-terminated at `argv[argc]`, so it can be passed to cc_run directly.
   Every string lives in this vector until cc_inv_free. */
typedef struct CcInv {
    char **argv;
    size_t argc;
} CcInv;

/* Build `cc -c C_FILE -o OBJ_FILE` for one unit. FP_MODE is FPM_STRICT (the
   strict flags of the C compiler family) or a relaxed mode owned by
   cc_fp_relaxed. The returned command line carries -std=c99, the floating
   point flags, -I for the runtime include and binding configuration
   directories, cc_options' user flags and, under --strict-c, the strict
   warning flags. A refused C compiler option is E409. */
bool cc_inv_compile(const Options *o, const TargetCfg *cfg, const CcInfo *cc,
                    const Paths *paths, const char *c_file, const char *obj_file,
                    int fp_mode, CcInv *out, Diags *d);

/* Build the link command line for INPUTS (in link order), adding the target
   file's link inputs and --ld-flag, then `-o OUT_FILE`. The same language
   flags and includes are passed as for a compile. A refused option among the
   user or target link arguments is E409. */
bool cc_inv_link(const Options *o, const TargetCfg *cfg, const CcInfo *cc,
                 const Paths *paths, const char *const *inputs, size_t ninputs,
                 const char *out_file, CcInv *out, Diags *d);

void cc_inv_free(CcInv *inv);

#endif
