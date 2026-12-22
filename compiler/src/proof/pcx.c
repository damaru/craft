#include "pcx.h"

#include <stdlib.h>
#include <string.h>

#include <stdarg.h>
#include <stdio.h>

#include "codes.h"
#include "diag.h"
#include "driver/options.h"
#include "driver/paths.h"
#include "sema/fsutil.h"
#include "sema/tcfg.h"

void proof_prelude_hash(const char *argv0, char out[65]) {
    Paths paths;
    char *file = NULL;
    char *text = NULL;
    size_t len = 0;

    if (!out)
        return;
    memset(out, '0', 64);
    out[64] = '\0';
    if (!paths_find(argv0, &paths))
        return;
    if (paths.prelude_dir)
        file = fs_join(paths.prelude_dir, "laws.craft");
    if (file)
        text = fs_read_all(file, &len);
    if (text) {
        fs_sha256_hex(text, len, out);
        free(text);
    }
    free(file);
    paths_free(&paths);
}

void proof_diag(ProofCx *pcx, unsigned code, Pos at, const char *fmt, ...) {
    char buf[1024];
    va_list ap;

    if (!pcx || !pcx->dg || pcx->quiet)
        return;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    diag_add(pcx->dg, SEV_ERROR, code, at, "%s", buf);
}

void proof_opts_default(ProofOpts *o) {
    if (!o)
        return;
    memset(o, 0, sizeof *o);
    o->require = GL_TESTED;
    o->seed = PROOF_DEFAULT_SEED;
    o->max_len = PROOF_DEFAULT_MAX_LEN;
    o->fuel = PROOF_DEFAULT_FUEL;
}

void proof_opts_from(ProofOpts *o, const void *driver_opts) {
    const Options *opt = (const Options *)driver_opts;

    proof_opts_default(o);
    if (!opt)
        return;
    if (opt->fuel > 0)
        o->fuel = opt->fuel;
    o->nobounds = opt->f_disable_boundscheck;
    if (opt->require) {
        if (strcmp(opt->require, "proved-strict") == 0) o->require = GL_PROVED_STRICT;
        else if (strcmp(opt->require, "proved") == 0)   o->require = GL_PROVED;
        else if (strcmp(opt->require, "assumed") == 0)  o->require = GL_ASSUMED;
        else                                            o->require = GL_TESTED;
    }
    if (opt->test_seed_set)
        o->seed = opt->test_seed;
    if (opt->test_max_len > 0)
        o->max_len = (unsigned)opt->test_max_len;
    if (opt->proof_report && strcmp(opt->proof_report, "json") == 0)
        o->json = true;
    o->emit_core = opt->emit_core_set;
    o->core_path = opt->emit_core;
    o->judge = opt->judge;
    o->dump_core = opt->dump_core;
    o->cache_dir = opt->proof_cache;
    proof_prelude_hash(opt->argv0, o->prelude_sha256);
}

void proof_target_from(ProofTarget *pt, const struct TargetCfg *tcfg) {
    if (!pt)
        return;
    pt->ptr_bits = (tcfg && tcfg->ptr_bits) ? tcfg->ptr_bits : 64u;
    pt->usize_bits = pt->ptr_bits;
    pt->isize_bits = pt->ptr_bits;
    pt->cshort = 16u;
    pt->cint = 32u;
    pt->clong = (pt->ptr_bits == 32u) ? 32u : 64u;
    pt->clonglong = 64u;
}

void proof_cx_init(ProofCx *pcx, Arena *ar, Interner *in, Diags *dg,
                   const ProofOpts *opt, ProofTarget tgt) {
    memset(pcx, 0, sizeof *pcx);
    pcx->ar = ar;
    pcx->in = in;
    pcx->dg = dg;
    pcx->core = core_new(ar, in);
    pcx->opt = opt;
    pcx->tgt = tgt;
    pcx->fuel.left = opt ? opt->fuel : PROOF_DEFAULT_FUEL;
    pcx->fuel.used = 0;
    pcx->next_var = 1;
}

void proof_cx_free(ProofCx *pcx) {
    if (!pcx)
        return;
    core_free(pcx->core);
    free(pcx->obls);
    free(pcx->fns);
    free(pcx->fn_reqs);
    free(pcx->dcerts);
    free(pcx->discharged);
    pcx->core = NULL;
    pcx->obls = NULL;
    pcx->fns = NULL;
    pcx->fn_reqs = NULL;
    pcx->dcerts = NULL;
    pcx->discharged = NULL;
}

Obl *proof_cx_add_obl(ProofCx *pcx) {
    Obl *o;

    if (pcx->nobls == pcx->cap_obls) {
        size_t ncap = base_cap_grow(pcx->cap_obls, pcx->nobls + 1, sizeof *pcx->obls, "proof obls");
        pcx->obls = (Obl *)base_realloc_n(pcx->obls, ncap, sizeof *pcx->obls, "proof obls");
        pcx->cap_obls = (uint32_t)ncap;
    }
    o = &pcx->obls[pcx->nobls];
    memset(o, 0, sizeof *o);
    o->id = pcx->nobls++;
    o->st = ST_OPEN;
    o->level = GL_NONE;
    return o;
}

void proof_cx_add_fn(ProofCx *pcx, CFn *fn) {
    uint32_t i;

    if (!pcx || !fn)
        return;
    for (i = 0; i < pcx->nfns; i++) {
        if (pcx->fns[i]->name == fn->name) {
            pcx->fns[i] = fn;
            return;
        }
    }
    if (pcx->nfns == pcx->cap_fns) {
        size_t ncap = base_cap_grow(pcx->cap_fns, pcx->nfns + 1, sizeof *pcx->fns, "proof fns");
        pcx->fns = (CFn **)base_realloc_n(pcx->fns, ncap, sizeof *pcx->fns, "proof fns");
        pcx->cap_fns = (uint32_t)ncap;
    }
    pcx->fns[pcx->nfns++] = fn;
}

CFn *proof_cx_find_fn(const ProofCx *pcx, Sym name) {
    uint32_t i;

    if (!pcx || !name)
        return NULL;
    for (i = 0; i < pcx->nfns; i++)
        if (pcx->fns[i]->name == name)
            return pcx->fns[i];
    return NULL;
}

FnReq *proof_cx_add_fn_req(ProofCx *pcx, Sym fn_name) {
    FnReq *r;

    if (!pcx)
        return NULL;
    if (pcx->nfn_reqs == pcx->cap_fn_reqs) {
        size_t ncap = base_cap_grow(pcx->cap_fn_reqs, pcx->nfn_reqs + 1, sizeof *pcx->fn_reqs, "proof fn_reqs");
        pcx->fn_reqs = (FnReq *)base_realloc_n(pcx->fn_reqs, ncap, sizeof *pcx->fn_reqs, "proof fn_reqs");
        pcx->cap_fn_reqs = (uint32_t)ncap;
    }
    r = &pcx->fn_reqs[pcx->nfn_reqs++];
    memset(r, 0, sizeof *r);
    r->fn_name = fn_name;
    return r;
}

const FnReq *proof_cx_find_fn_req(const ProofCx *pcx, Sym fn_name) {
    uint32_t i;

    if (!pcx || !fn_name)
        return NULL;
    for (i = 0; i < pcx->nfn_reqs; i++)
        if (pcx->fn_reqs[i].fn_name == fn_name)
            return &pcx->fn_reqs[i];
    return NULL;
}

void proof_cx_add_dcert(ProofCx *pcx, DCert dc) {
    if (!pcx)
        return;
    if (pcx->ndcerts == pcx->cap_dcerts) {
        size_t ncap = base_cap_grow(pcx->cap_dcerts, pcx->ndcerts + 1, sizeof *pcx->dcerts, "proof dcerts");
        pcx->dcerts = (DCert *)base_realloc_n(pcx->dcerts, ncap, sizeof *pcx->dcerts, "proof dcerts");
        pcx->cap_dcerts = (uint32_t)ncap;
    }
    pcx->dcerts[pcx->ndcerts++] = dc;
}

void proof_cx_mark_discharged(ProofCx *pcx, uint32_t call_id) {
    uint32_t i;

    if (!pcx || call_id == 0)
        return;
    for (i = 0; i < pcx->ndischarged; i++)
        if (pcx->discharged[i] == call_id)
            return;
    if (pcx->ndischarged == pcx->cap_discharged) {
        size_t ncap = base_cap_grow(pcx->cap_discharged, pcx->ndischarged + 1, sizeof *pcx->discharged, "proof discharged");
        pcx->discharged = (uint32_t *)base_realloc_n(pcx->discharged, ncap, sizeof *pcx->discharged, "proof discharged");
        pcx->cap_discharged = (uint32_t)ncap;
    }
    pcx->discharged[pcx->ndischarged++] = call_id;
}

VarId proof_cx_fresh_var(ProofCx *pcx) {
    return pcx->next_var++;
}

bool proof_fuel_step(ProofCx *pcx, Sym where, Pos at) {
    if (!pcx)
        return false;
    pcx->fuel.where = where;
    if (pcx->fuel.left == 0) {
        if (pcx->dg) {
            const char *nm = where ? intern_str(pcx->in, where, NULL) : "<proof>";
            diag_add(pcx->dg, SEV_ERROR, E_600, at,
                     "fuel exhausted in `%s` after %llu steps",
                     nm ? nm : "<proof>",
                     (unsigned long long)pcx->fuel.used);
        }
        return false;
    }
    pcx->fuel.left--;
    pcx->fuel.used++;
    return true;
}
