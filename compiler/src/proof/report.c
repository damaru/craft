#include "proof.h"

#include <stdio.h>
#include <string.h>

#include "json.h"

static const char *sym_txt(const ProofCx *pcx, Sym s) {
    if (!s || !pcx || !pcx->in)
        return "<law>";
    {
        const char *t = intern_str(pcx->in, s, NULL);
        return t ? t : "<law>";
    }
}

void report_text(const ProofCx *pcx, const ProofResult *res, FILE *out) {
    uint32_t i, j;

    if (!res || !out)
        return;
    if (res->nobounds) {
        fputs("bounds checks disabled\n", out);
        fputs("statuses hold only for runs without out-of-range indexes\n", out);
    } else {
        fprintf(out, "bounds checks: %u elided, %u guards hoisted (semantics still checked)\n",
                res->bounds_elided, res->bounds_guards);
    }
    fprintf(out, "prelude: %u entries, %u assumed, %u tested over all() (sha256 %s)\n",
            res->prelude_entries, res->prelude_assumed, res->prelude_tested,
            res->prelude_sha256);
    for (i = 0; i < res->nobls; i++) {
        const Obl *o = &res->obls[i];
        fprintf(out, "  %-28s %s", sym_txt(pcx, o->name), status_name(o->st));
        if (o->st == ST_ASSUMED && o->reason)
            fprintf(out, ": %s", o->reason);
        else if (o->st == ST_CHECKED_BY && o->reason)
            fprintf(out, " %s", o->reason);
        else if (o->st == ST_TESTED && o->domain)
            fprintf(out, " (%s)", o->domain);
        if ((o->st == ST_PROVED || o->st == ST_PROVED_ASSUMING) && o->main_only)
            fputs(" (main checker only)", out);
        if (o->deps.n > 0) {
            fputs(" [assumes:", out);
            for (j = 0; j < o->deps.n; j++) {
                if (j > 0) fputc(',', out);
                fprintf(out, " %s", sym_txt(pcx, o->deps.v[j].name));
            }
            fputc(']', out);
        }
        fputc('\n', out);
        if (o->st == ST_FAILED && o->fail) {
            if (o->fail->counterex) {
                fprintf(out, "    counterexample #%llu: %s (%s)\n",
                        (unsigned long long)o->fail->input_index,
                        o->fail->counterex,
                        o->fail->step ? o->fail->step : "false");
            } else {
                fprintf(out, "    step: %s\n", o->fail->step ? o->fail->step : "proof failed");
                if (o->fail->expected)
                    fprintf(out, "    expected: %s\n", o->fail->expected);
                if (o->fail->observed)
                    fprintf(out, "    observed: %s\n", o->fail->observed);
            }
        }
    }
}

void report_json(const ProofCx *pcx, const ProofResult *res, FILE *out) {
    uint32_t i;

    if (!res || !out)
        return;
    if (!res->nobounds)
        fprintf(out, "{\"bounds_elided\":%u,\"bounds_guards\":%u,\"bounds_semantics\":\"checked\"}\n",
                res->bounds_elided, res->bounds_guards);
    for (i = 0; i < res->nobls; i++) {
        const Obl *o = &res->obls[i];
        fprintf(out, "{\"law\":\"%s\",\"mode\":\"%s\",\"status\":\"%s\",\"main_only\":%s",
                sym_txt(pcx, o->name), mode_name(o->mode), status_name(o->st),
                o->main_only ? "true" : "false");
        if (o->st == ST_FAILED && o->fail && o->fail->counterex) {
            fprintf(out, ",\"input_index\":%llu,\"counterexample\":\"%s\"",
                    (unsigned long long)o->fail->input_index, o->fail->counterex);
        }
        fputs("}\n", out);
    }
}

int gate_exit(const ProofResult *res, GateLevel require) {
    uint32_t i;

    if (!res)
        return 0;
    for (i = 0; i < res->nobls; i++) {
        const Obl *o = &res->obls[i];
        GateLevel lv = obl_level(o);
        if (o->st == ST_FAILED || o->st == ST_OPEN)
            return 1;
        if (lv < require)
            return 1;
    }
    return 0;
}
