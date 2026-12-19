#include "modes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "codes.h"
#include "eval.h"
#include "testgen.h"

static bool parse_domain(const Obl *obl, Domain *dom) {
    memset(dom, 0, sizeof *dom);
    if (!obl->domain || strcmp(obl->domain, "all()") == 0) {
        dom->k = D_ALL;
        return true;
    }
    if (strncmp(obl->domain, "sample", 6) == 0) {
        dom->k = D_SAMPLE;
        dom->n = 128;
        if (obl->domain[6] == '(') {
            unsigned long long n = strtoull(obl->domain + 7, NULL, 10);
            if (n > 0)
                dom->n = (uint64_t)n;
        }
        return true;
    }
    dom->k = D_SAMPLE;
    dom->n = 128;
    return true;
}

static const char *format_counterexample(ProofCx *pcx, const Obl *obl, Val **args) {
    char buf[512];
    size_t pos = 0;
    uint32_t i;
    char *copy;

    buf[0] = '\0';
    for (i = 0; i < obl->np; i++) {
        char vbuf[128];
        const char *pnm = (obl->pnames && obl->pnames[i])
                        ? intern_str(pcx->in, obl->pnames[i], NULL) : "_";
        val_text(vbuf, sizeof vbuf, args[i]);
        if (i > 0 && pos + 2 < sizeof buf) {
            buf[pos++] = ',';
            buf[pos++] = ' ';
        }
        {
            int w = snprintf(buf + pos, sizeof buf - pos, "%s = %s",
                             pnm ? pnm : "_", vbuf);
            if (w > 0)
                pos += (size_t)w < sizeof buf - pos ? (size_t)w : sizeof buf - pos - 1;
        }
    }
    copy = (char *)arena_alloc(pcx->ar, pos + 1);
    memcpy(copy, buf, pos + 1);
    return copy;
}

void mode_run_test(ProofCx *pcx, Obl *obl) {
    Domain dom;
    uint64_t total = 0, idx;
    Rng rng;
    Val **args = NULL;

    if (!pcx || !obl)
        return;
    if (!parse_domain(obl, &dom)) {
        obl->st = ST_FAILED;
        obl->level = GL_NONE;
        return;
    }
    if (dom.k == D_ALL) {
        if (!dom_size(pcx->core, obl->ptys, obl->np, &total)) {
            if (pcx->dg) {
                const char *nm = obl->name ? intern_str(pcx->in, obl->name, NULL) : "<law>";
                diag_add(pcx->dg, SEV_ERROR, E_500, obl->at,
                         "`all()` domain for `%s` exceeds 2^20 values or is not finite",
                         nm ? nm : "<law>");
            }
            obl->st = ST_FAILED;
            obl->level = GL_NONE;
            return;
        }
    } else if (dom.k == D_RANGE) {
        total = dom.hi >= dom.lo ? (uint64_t)(dom.hi - dom.lo) + (dom.incl ? 1u : 0u) : 0;
    } else {
        total = dom.n;
    }

    rng = rng_for_obl(pcx->opt ? pcx->opt->seed : PROOF_DEFAULT_SEED, obl->qname);
    if (obl->np > 0)
        args = (Val **)xcalloc(obl->np, sizeof *args);

    for (idx = 0; idx < total; idx++) {
        EvalOut eo;

        if (!test_input(pcx, obl, &dom, &rng, idx, args)) {
            obl->st = ST_FAILED;
            obl->level = GL_NONE;
            free(args);
            return;
        }
        eo = eval_prop(pcx, obl->prop, obl->params, args, obl->np,
                       (const CFn *const *)pcx->fns, pcx->nfns);
        if (!eo.ok || !eo.v || eo.v->k != V_BOOL || eo.v->i == 0) {
            Fail *f = (Fail *)arena_alloc(pcx->ar, sizeof *f);
            memset(f, 0, sizeof *f);
            f->law = obl->name;
            f->at = obl->at;
            f->step = eo.ok ? "counterexample" : (eo.msg ? eo.msg : "trap");
            f->counterex = format_counterexample(pcx, obl, args);
            f->input_index = idx;
            obl->fail = f;
            obl->st = ST_FAILED;
            obl->level = GL_NONE;
            free(args);
            return;
        }
    }

    free(args);
    obl->st = ST_TESTED;
    obl->level = obl_level(obl);
}
