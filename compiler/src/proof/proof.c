#include "proof.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "facts_judge.h"
#include "from_hir.h"
#include "modes.h"

static int cmp_u32(const void *a, const void *b) {
    uint32_t x = *(const uint32_t *)a;
    uint32_t y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

ProofResult *proof_run_unit(ProofCx *pcx, const struct HirUnit *unit, const struct SirUnit *sir) {
    ProofResult *res;
    uint32_t i;

    if (!pcx)
        return NULL;
    pcx->unit = unit;
    pcx->sir = sir;

    collect_laws(pcx, unit);
    collect_contracts(pcx, unit);
    collect_sats(pcx, unit);
    collect_calls(pcx, unit, sir);

    for (i = 0; i < pcx->nobls; i++) {
        Obl *o = &pcx->obls[i];
        if ((unsigned)o->mode < (unsigned)MD_COUNT && mode_ops[o->mode].run)
            mode_ops[o->mode].run(pcx, o);
        o->level = obl_level(o);
    }

    res = (ProofResult *)arena_alloc(pcx->ar, sizeof *res);
    memset(res, 0, sizeof *res);
    res->obls = pcx->obls;
    res->nobls = pcx->nobls;
    res->fns = pcx->fns;
    res->nfns = pcx->nfns;
    res->dcerts = pcx->dcerts;
    res->ndcerts = pcx->ndcerts;
    if (pcx->ndischarged > 1)
        qsort(pcx->discharged, pcx->ndischarged, sizeof(uint32_t), cmp_u32);
    res->discharged = pcx->discharged;
    res->ndischarged = pcx->ndischarged;
    res->nobounds = pcx->opt ? pcx->opt->nobounds : false;
    res->seed = pcx->opt ? pcx->opt->seed : PROOF_DEFAULT_SEED;
    res->max_len = pcx->opt ? pcx->opt->max_len : PROOF_DEFAULT_MAX_LEN;
    res->tgt = pcx->tgt;
    memset(res->prelude_sha256, '0', 64);
    res->prelude_sha256[64] = '\0';
    return res;
}

bool proof_discharged(const ProofResult *res, uint32_t call_id) {
    uint32_t lo = 0, hi;

    if (!res || !res->discharged || res->ndischarged == 0)
        return false;
    hi = res->ndischarged;
    while (lo < hi) {
        uint32_t mid = lo + (hi - lo) / 2;
        if (res->discharged[mid] == call_id)
            return true;
        if (res->discharged[mid] < call_id)
            lo = mid + 1;
        else
            hi = mid;
    }
    return false;
}

static const char *sym_name(const ProofCx *pcx, Sym s) {
    if (!s || !pcx || !pcx->in)
        return "_";
    {
        const char *t = intern_str(pcx->in, s, NULL);
        return t ? t : "_";
    }
}

void proof_dump_core(const ProofCx *pcx, const ProofResult *res, FILE *out) {
    uint32_t i, j;

    if (!pcx || !res || !out)
        return;
    fputs("(core 1\n", out);
    fprintf(out, "  (target (usize %u) (isize %u) (cshort %u) (cint %u) (clong %u) (clonglong %u) (ptr %u) (endian little))\n",
            res->tgt.usize_bits, res->tgt.isize_bits, res->tgt.cshort, res->tgt.cint,
            res->tgt.clong, res->tgt.clonglong, res->tgt.ptr_bits);
    fprintf(out, "  (eval (fuel %llu) (max-depth 256))\n",
            (unsigned long long)(pcx->opt ? pcx->opt->fuel : PROOF_DEFAULT_FUEL));
    fprintf(out, "  (tests (seed 0x%016llx) (maxlen %u))\n",
            (unsigned long long)res->seed, res->max_len);
    fprintf(out, "  (prelude (sha256 %s) (entries %u))\n",
            res->prelude_sha256, res->prelude_entries);
    for (i = 0; i < core_enum_count(pcx->core); i++) {
        const CEnumDecl *ed = core_enum_at(pcx->core, i);
        fprintf(out, "  (enum-decl %s (underlying ", sym_name(pcx, ed->name));
        if (ed->underlying)
            core_print_ty(pcx->core, ed->underlying, out);
        else
            fputs("none", out);
        fputc(')', out);
        for (j = 0; j < ed->nvariants; j++) {
            uint32_t k;
            fprintf(out, " (variant %s (disc %llu)", sym_name(pcx, ed->variants[j].name),
                    (unsigned long long)ed->variants[j].disc);
            for (k = 0; k < ed->variants[j].npayload; k++) {
                fputc(' ', out);
                core_print_ty(pcx->core, ed->variants[j].payload[k], out);
            }
            fputc(')', out);
        }
        fputs(")\n", out);
    }
    for (i = 0; i < res->nfns; i++) {
        fputs("  ", out);
        core_print_fn(pcx->core, res->fns[i], out);
    }
    for (i = 0; i < res->nobls; i++) {
        const Obl *o = &res->obls[i];
        fprintf(out, "  (law %s (mode %s) (tparams) (params",
                sym_name(pcx, o->name), mode_name(o->mode));
        for (j = 0; j < o->np; j++) {
            fprintf(out, " (%s ", sym_name(pcx, o->pnames ? o->pnames[j] : 0));
            core_print_ty(pcx->core, o->ptys[j], out);
            fputc(')', out);
        }
        fputs(") (prop ", out);
        core_print_node(pcx->core, o->prop, out);
        fputc(')', out);
        if (o->proof) {
            fputs(" (proof ", out);
            core_print_node(pcx->core, o->proof, out);
            fputc(')', out);
        }
        fputs(" (claims", out);
        for (j = 0; j < o->deps.n; j++) {
            fprintf(out, " %s", sym_name(pcx, o->deps.v[j].name));
        }
        fputs("))\n", out);
    }
    for (i = 0; i < res->ndcerts; i++) {
        const DCert *dc = &res->dcerts[i];
        fprintf(out, "  (dcert %u (req ", dc->call_id);
        core_print_node(pcx->core, dc->req, out);
        fputs(") (facts", out);
        for (j = 0; j < dc->nfacts; j++) {
            fputs(" (", out);
            core_print_node(pcx->core, dc->facts[j], out);
            fprintf(out, " %s)", dc->fvals[j] ? "true" : "false");
        }
        fputs(") (deriv ", out);
        if (dc->rule == DR_FACT)
            fprintf(out, "(d-fact %u)", dc->fact_idx);
        else
            fputs("(d-closed)", out);
        fputs("))\n", out);
    }
    fputs(")\n", out);
}
