#include "caps.h"

#include <stdio.h>

#include "codes.h"

/* Report E214 at the use with a fix-it naming the CLI option or target-file key
 * (spec/bindings.md §1.4, §3.6; Q171, Q172). */
void capmsg_e214(Diags *d, Pos at, const char *item, CapSet missing,
                 const TargetCfg *cfg) {
    const char *nm = (item && item[0]) ? item : "<item>";
    DiagId id;

    if (!d || missing == 0)
        return;

    /* Family E214 wins over missing target capabilities when OS binding is none
     * (spec/bindings.md §3.6). */
    if (missing & CAPS_FAMILIES) {
        Cap fam = CAP_OS;
        if (missing & CAPB(CAP_OS))        fam = CAP_OS;
        else if (missing & CAPB(CAP_FS))   fam = CAP_FS;
        else if (missing & CAPB(CAP_PROC)) fam = CAP_PROC;
        else if (missing & CAPB(CAP_NET))  fam = CAP_NET;
        else if (missing & CAPB(CAP_TIME)) fam = CAP_TIME;

        id = diag_add(d, SEV_ERROR, E_214, at,
                      "`%s` requires capability `%s`, which is not available with `--os-binding=none`",
                      nm, cap_name(fam));
        diag_fix(d, id, at, at, "", "select an OS binding such as `--os-binding=posix`");
        return;
    }

    if (missing & CAPB(CAP_GC)) {
        id = diag_add(d, SEV_ERROR, E_214, at,
                      "`%s` requires capability `gc`, which is not available with `--gc-binding=none`",
                      nm);
        diag_fix(d, id, at, at, "", "select a GC binding such as `--gc-binding=boehm`");
        return;
    }

    if (missing & CAPS_TARGET_C) {
        Cap tc = CAP_C_STDIO;
        char fixbuf[96];
        if (missing & CAPB(CAP_C_SETJMP))      tc = CAP_C_SETJMP;
        else if (missing & CAPB(CAP_C_STDIO))  tc = CAP_C_STDIO;
        else if (missing & CAPB(CAP_C_STDLIB)) tc = CAP_C_STDLIB;
        else if (missing & CAPB(CAP_C_TIME))   tc = CAP_C_TIME;

        id = diag_add(d, SEV_ERROR, E_214, at,
                      "`%s` requires target capability `%s`, which is disabled in target `%s`",
                      nm, cap_name(tc), (cfg && cfg->name) ? cfg->name : "current");
        snprintf(fixbuf, sizeof fixbuf, "enable `%s = true` in the target configuration", cap_name(tc));
        diag_fix(d, id, at, at, "", fixbuf);
        return;
    }

    (void)diag_add(d, SEV_ERROR, E_214, at,
                   "`%s` requires a capability not enabled in the current target", nm);
}
