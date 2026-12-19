#include "modes.h"

void mode_run_assume(ProofCx *pcx, Obl *obl) {
    (void)pcx;
    if (!obl)
        return;
    obl->st = ST_ASSUMED;
    obl->level = obl_level(obl);
}
