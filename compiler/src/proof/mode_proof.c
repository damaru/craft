#include "modes.h"

#include <string.h>

#include "check.h"
#include "norm.h"

void mode_run_proof(ProofCx *pcx, Obl *obl) {
    NormCx ncx;
    ProofGoal goal;
    Fail *fail = NULL;

    if (!pcx || !obl)
        return;
    obl->main_only = 1;
    if (!obl->proof) {
        obl->st = ST_OPEN;
        obl->level = GL_NONE;
        return;
    }

    norm_cx_init(&ncx, pcx, (const CFn *const *)pcx->fns, pcx->nfns, &obl->deps);
    memset(&goal, 0, sizeof goal);
    goal.law_name = obl->name;
    goal.prop = obl->prop;
    goal.params = obl->params;
    goal.ptys = obl->ptys;
    goal.np = obl->np;

    if (!check_proof(&ncx, obl->proof, &goal, &fail)) {
        obl->st = ST_FAILED;
        obl->fail = fail;
        obl->level = GL_NONE;
    } else if (goal.has_todo) {
        obl->st = ST_OPEN;
        obl->level = GL_NONE;
    } else {
        bool only_prelude = true;
        uint32_t i;
        for (i = 0; i < obl->deps.n; i++) {
            if (obl->deps.v[i].kind != AS_PRELUDE) {
                only_prelude = false;
                break;
            }
        }
        if (obl->deps.n == 0)
            obl->st = ST_PROVED;
        else if (only_prelude)
            obl->st = ST_PROVED_PRELUDE;
        else
            obl->st = ST_PROVED_ASSUMING;
        obl->level = obl_level(obl);
    }

    norm_cx_free(&ncx);
}
