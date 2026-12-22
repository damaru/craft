#include "modes.h"

#include "codes.h"
#include "sema/hir.h"

void mode_run_assume(ProofCx *pcx, Obl *obl) {
    (void)pcx;
    if (!obl)
        return;
    obl->st = ST_ASSUMED;
    obl->level = obl_level(obl);
}

/* `by axiom("reason")` is permitted ONLY in compiler-provided prelude/laws.craft;
 * using it in any other unit is E116 (prelude-laws-and-require-proved). */
void mode_run_axiom(ProofCx *pcx, Obl *obl) {
    if (!obl)
        return;
    if (pcx && pcx->unit && !pcx->unit->provided) {
        if (pcx->dg) {
            diag_add(pcx->dg, SEV_ERROR, E_116, obl->at,
                     "`by axiom` is restricted to compiler-provided `prelude/laws.craft`");
        }
        obl->st = ST_FAILED;
        obl->level = GL_NONE;
        return;
    }
    obl->st = ST_AXIOM;
    obl->level = obl_level(obl);
}
