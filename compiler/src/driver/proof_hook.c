#include "proof_hook.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "codes.h"
#include "check/check.h"
#include "proof/corefile.h"
#include "proof/pcx.h"
#include "proof/proof.h"

bool proof_hook_requested(const Options *o) {
    if (!o)
        return false;
    return o->dump_core || o->emit_core_set || o->judge ||
           o->proof_report != NULL || o->require != NULL;
}

static void find_judge_bin(const char *argv0, char *buf, size_t cap) {
    const char *slash = argv0 ? strrchr(argv0, '/') : NULL;

    if (slash) {
        size_t dlen = (size_t)(slash - argv0);
        if (dlen + 7 < cap) {
            memcpy(buf, argv0, dlen);
            memcpy(buf + dlen, "/judge", 7);
            return;
        }
    }
    snprintf(buf, cap, "build/judge");
}

int proof_hook_run(Session *s, Sema *sema, const HirUnit *u, const TargetCfg *tcfg) {
    ProofOpts popts;
    ProofTarget ptgt;
    ProofCx pcx;
    ProofResult *res;
    int rc = 0;

    if (!s || !sema || !u || !proof_hook_requested(s->opt))
        return 0;

    proof_opts_from(&popts, s->opt);
    proof_target_from(&ptgt, tcfg);
    proof_cx_init(&pcx, sema->arena, sema->in, sema->diags, &popts, ptgt);
    pcx.sema = sema;

    res = proof_run_unit(&pcx, u, check_last_sir());
    if (!res) {
        proof_cx_free(&pcx);
        return 1;
    }

    if (popts.dump_core)
        proof_dump_core(&pcx, res, stdout);

    if (popts.emit_core || popts.judge) {
        char tmp_core[128];
        const char *cpath = popts.core_path;
        if (!cpath) {
            snprintf(tmp_core, sizeof tmp_core, "/tmp/craft_m7_%lu.core", (unsigned long)getpid());
            cpath = tmp_core;
        }
        if (core_file_write(&pcx, res, cpath) != 0) {
            fprintf(stderr, "craft: error: cannot write core file %s\n", cpath);
            rc = 2;
        } else if (popts.judge) {
            char jbin[512];
            find_judge_bin(s->opt->argv0, jbin, sizeof jbin);
            if (judge_run(&pcx, jbin, cpath, NULL, res) != 0)
                rc = 1;
        }
        if (!popts.core_path && !popts.emit_core)
            remove(cpath);
    }

    if (s->opt->proof_report) {
        if (popts.json)
            report_json(&pcx, res, stdout);
        else
            report_text(&pcx, res, stdout);
    }

    if (rc == 0 && s->opt->require) {
        if (gate_exit(res, popts.require) != 0) {
            uint32_t i;
            for (i = 0; i < res->nobls; i++) {
                const Obl *o = &res->obls[i];
                if (o->st != ST_FAILED && (o->st == ST_OPEN || obl_level(o) < popts.require)) {
                    const char *nm = o->name ? intern_str(sema->in, o->name, NULL) : "<law>";
                    diag_add(sema->diags, SEV_ERROR, E_514, o->at,
                             "obligation `%s` has status `%s`, below required gate `%s`",
                             nm ? nm : "<law>", status_name(o->st), s->opt->require);
                }
            }
            rc = 1;
        }
    }

    if (diags_count(sema->diags, SEV_ERROR) > 0 && rc == 0)
        rc = 1;

    proof_cx_free(&pcx);
    return rc;
}
