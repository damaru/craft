#include "modes.h"

void mode_run_static(ProofCx *pcx, Obl *obl) {
    (void)pcx;
    if (!obl)
        return;
    obl->st = ST_OPEN;
    obl->level = GL_NONE;
}
