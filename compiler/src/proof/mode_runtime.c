#include "modes.h"

void mode_run_runtime(ProofCx *pcx, Obl *obl) {
    (void)pcx;
    if (!obl)
        return;
    obl->st = ST_RUNTIME;
    obl->level = obl_level(obl);
}
