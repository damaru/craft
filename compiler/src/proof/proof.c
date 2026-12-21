#include "proof.h"
#include "sir/bounds.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "facts_judge.h"
#include "from_hir.h"
#include "modes.h"
#include "proof_cache.h"

static uint64_t hash_u64(uint64_t h, uint64_t v) {
    h ^= v;
    h *= UINT64_C(1099511628211);
    return h;
}

static uint64_t hash_str(uint64_t h, const char *s) {
    if (!s)
        return hash_u64(h, 0);
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= UINT64_C(1099511628211);
    }
    return hash_u64(h, 0xFFu);
}

#define HASH_MEMO_SZ 1024u

typedef struct HashMemo {
    CId key[HASH_MEMO_SZ];
    uint64_t val[HASH_MEMO_SZ];
    uint32_t visits;
} HashMemo;

static uint64_t hash_core_node(const ProofCx *pcx, HashMemo *m, CId id, unsigned depth) {
    const CNode *nd;
    uint32_t k, slot;
    uint64_t h;

    if (!id || depth > 64 || m->visits > 65536u)
        return UINT64_C(0x9e3779b97f4a7c15);
    slot = id & (HASH_MEMO_SZ - 1u);
    if (m->key[slot] == id)
        return m->val[slot];
    m->visits++;
    m->key[slot] = id;
    m->val[slot] = UINT64_C(0x517cc1b727220a95);
    nd = core_get(pcx->core, id);
    if (!nd)
        return m->val[slot];
    h = UINT64_C(14695981039346656037);
    h = hash_u64(h, (uint64_t)nd->k);
    h = hash_u64(h, (uint64_t)nd->op);
    h = hash_u64(h, nd->lit);
    if (nd->name && pcx->in)
        h = hash_str(h, intern_str(pcx->in, nd->name, NULL));
    if (nd->ty && nd->ty != id)
        h = hash_u64(h, hash_core_node(pcx, m, nd->ty, depth + 1));
    h = hash_u64(h, nd->n);
    for (k = 0; k < nd->n; k++)
        h = hash_u64(h, hash_core_node(pcx, m, nd->kid[k], depth + 1));
    m->key[slot] = id;
    m->val[slot] = h;
    return h;
}

static uint64_t obl_cache_key(const ProofCx *pcx, const Obl *o) {
    char sig[48];
    HashMemo memo;
    uint64_t h = UINT64_C(14695981039346656037);
    uint32_t j;

    memset(&memo, 0, sizeof memo);
    h = hash_u64(h, pcx->tgt.ptr_bits);
    h = hash_u64(h, pcx->opt ? pcx->opt->max_len : PROOF_DEFAULT_MAX_LEN);
    h = hash_str(h, o->domain);
    h = hash_u64(h, o->np);
    for (j = 0; j < o->np; j++)
        h = hash_u64(h, hash_core_node(pcx, &memo, o->ptys ? o->ptys[j] : 0, 0));
    h = hash_u64(h, hash_core_node(pcx, &memo, o->prop, 0));
    h = hash_u64(h, hash_core_node(pcx, &memo, o->proof, 0));
    for (j = 0; j < pcx->nfns; j++) {
        h = hash_u64(h, hash_core_node(pcx, &memo, pcx->fns[j]->ret, 0));
        h = hash_u64(h, hash_core_node(pcx, &memo, pcx->fns[j]->body, 0));
    }
    snprintf(sig, sizeof sig, "%016llx", (unsigned long long)h);
    return proof_cache_key(o->qname, sig, mode_name(o->mode),
                           pcx->opt ? pcx->opt->seed : PROOF_DEFAULT_SEED);
}

static int cmp_u32(const void *a, const void *b) {
    uint32_t x = *(const uint32_t *)a;
    uint32_t y = *(const uint32_t *)b;
    return (x > y) - (x < y);
}

static void count_bounds(const SirBody *b, Arena *a, uint32_t *elided,
                         uint32_t *guards) {
    SirBoundsPlan *plan;
    uint32_t i;

    if (!b)
        return;
    for (i = 0; i < b->nclosures; i++)
        count_bounds(b->closures ? b->closures[i] : NULL, a, elided, guards);
    plan = sir_bounds_analyze((SirBody *)(uintptr_t)b, a, false);
    if (!plan)
        return;
    *elided += plan->elided;
    *guards += plan->nguards;
}

ProofResult *proof_run_unit(ProofCx *pcx, const struct HirUnit *unit, const struct SirUnit *sir) {
    ProofResult *res;
    uint32_t i;
    const char *cdir;

    if (!pcx)
        return NULL;
    pcx->unit = unit;
    pcx->sir = sir;
    cdir = (pcx->opt && pcx->opt->cache_dir && pcx->opt->cache_dir[0]) ? pcx->opt->cache_dir : NULL;

    collect_laws(pcx, unit);
    collect_contracts(pcx, unit);
    collect_sats(pcx, unit);
    collect_calls(pcx, unit, sir);

    for (i = 0; i < pcx->nobls; i++) {
        Obl *o = &pcx->obls[i];
        bool cacheable = cdir && (o->mode == MD_PROOF || o->mode == MD_TEST);
        uint64_t ckey = 0;
        int cached_ok = 0;

        if (cacheable) {
            ckey = obl_cache_key(pcx, o);
            if (proof_cache_lookup(cdir, ckey, &cached_ok) && cached_ok == 1) {
                o->st = (o->mode == MD_PROOF) ? ST_PROVED : ST_TESTED;
                o->level = obl_level(o);
                continue;
            }
        }
        if ((unsigned)o->mode < (unsigned)MD_COUNT && mode_ops[o->mode].run)
            mode_ops[o->mode].run(pcx, o);
        o->level = obl_level(o);
        if (cacheable && o->deps.n == 0 &&
            ((o->mode == MD_PROOF && o->st == ST_PROVED) ||
             (o->mode == MD_TEST && o->st == ST_TESTED)))
            (void)proof_cache_store(cdir, ckey, 1);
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
    if (!res->nobounds && sir && sir->bodies) {
        Arena *ba = arena_new();
        uint32_t bi;

        if (ba) {
            for (bi = 0; bi < sir->nbodies; bi++)
                count_bounds(sir->bodies[bi], ba, &res->bounds_elided,
                             &res->bounds_guards);
            arena_free(ba);
        }
    }
    res->seed = pcx->opt ? pcx->opt->seed : PROOF_DEFAULT_SEED;
    res->max_len = pcx->opt ? pcx->opt->max_len : PROOF_DEFAULT_MAX_LEN;
    res->tgt = pcx->tgt;
    memset(res->prelude_sha256, '0', 64);
    res->prelude_sha256[64] = '\0';
    if (pcx->opt && pcx->opt->prelude_sha256[0]) {
        memcpy(res->prelude_sha256, pcx->opt->prelude_sha256, 64);
        res->prelude_sha256[64] = '\0';
    }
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
