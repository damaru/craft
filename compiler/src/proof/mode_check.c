#include "mode_check.h"
#include "modes.h"

#include <string.h>

#include "check.h"
#include "norm.h"

typedef struct CheckerEntry {
    const char *name;
    CheckFn fn;
    void *ud;
} CheckerEntry;

static CheckerEntry g_checkers[32];
static uint32_t g_ncheckers = 0;

void proof_register_checker(const char *name, CheckFn fn, void *ud) {
    uint32_t i;

    if (!name || !fn)
        return;
    for (i = 0; i < g_ncheckers; i++) {
        if (strcmp(g_checkers[i].name, name) == 0) {
            g_checkers[i].fn = fn;
            g_checkers[i].ud = ud;
            return;
        }
    }
    if (g_ncheckers < 32) {
        g_checkers[g_ncheckers].name = name;
        g_checkers[g_ncheckers].fn = fn;
        g_checkers[g_ncheckers].ud = ud;
        g_ncheckers++;
    }
}

void proof_clear_checkers(void) {
    g_ncheckers = 0;
}

static const CheckerEntry *find_checker(const char *name) {
    uint32_t i;

    if (!name)
        return NULL;
    for (i = 0; i < g_ncheckers; i++) {
        if (strcmp(g_checkers[i].name, name) == 0)
            return &g_checkers[i];
    }
    return NULL;
}

void mode_run_check(ProofCx *pcx, Obl *obl) {
    const CheckerEntry *ce;
    CheckGoal cg;
    CheckVerdict v;

    if (!pcx || !obl)
        return;
    ce = find_checker(obl->reason);
    if (!ce) {
        obl->st = ST_OPEN;
        obl->level = GL_NONE;
        return;
    }

    memset(&cg, 0, sizeof cg);
    cg.name = obl->name;
    cg.params = obl->params;
    cg.pnames = obl->pnames;
    cg.ptys = obl->ptys;
    cg.np = obl->np;
    cg.target = obl->prop;

    v = ce->fn(pcx, &cg, ce->ud);
    switch (v.kind) {
    case CV_PASS:
        obl->st = ST_CHECKED_BY;
        obl->level = obl_level(obl);
        break;

    case CV_PROOF:
        /* Returned proof term is verified by Part C and kept for `judge`! */
        obl->proof = v.proof_term;
        obl->mode = MD_PROOF;
        mode_run_proof(pcx, obl);
        break;

    case CV_FAIL:
    default: {
        Fail *f = (Fail *)arena_alloc(pcx->ar, sizeof *f);
        memset(f, 0, sizeof *f);
        f->law = obl->name;
        f->at = obl->at;
        f->step = v.reason ? v.reason : "checker returned Fail";
        obl->fail = f;
        obl->st = ST_FAILED;
        obl->level = GL_NONE;
        break;
    }
    }
}
