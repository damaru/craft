#ifndef SC_PROOF_PCX_H
#define SC_PROOF_PCX_H

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "diag.h"
#include "core.h"
#include "obl.h"

/* Proof checker context, options, target widths, and shared fuel counter.
 * Diagnostic codes come from base/codes.h (E_500..E_514, E_600, E_603, E_609). */

struct Options;
struct HirUnit;
struct SirUnit;
struct Sema;
struct TargetCfg;

typedef struct ProofTarget {
    unsigned usize_bits;
    unsigned isize_bits;
    unsigned cshort;
    unsigned cint;
    unsigned clong;
    unsigned clonglong;
    unsigned ptr_bits;
} ProofTarget;

typedef struct ProofOpts {
    GateLevel require;
    uint64_t seed;
    unsigned max_len;
    uint64_t fuel;
    bool judge;
    bool emit_core;
    bool dump_core;
    bool json;     /* --proof-report=json */
    bool nobounds; /* --f-disable-boundscheck */
    const char *core_path;
    const char *judge_path;
    const char *cache_dir; /* --proof-cache=DIR */
    char prelude_sha256[65]; /* prelude/laws.craft digest, recorded per unit */
} ProofOpts;

typedef struct Fuel {
    uint64_t left;
    uint64_t used;
    Sym where;
} Fuel;

typedef struct FnReq {
    Sym fn_name;
    VarId *params;
    Sym *pnames;
    CId *ptys;
    uint32_t np;
    CId *reqs;
    uint32_t nreqs;
    Pos at;
} FnReq;

typedef struct DCert {
    uint32_t call_id;
    Sym callee;
    CId req;
    CId *facts;
    uint8_t *fvals;
    uint32_t nfacts;
    uint8_t rule;     /* DRule from facts_judge.h */
    uint32_t fact_idx;
} DCert;

typedef struct ProofResult {
    Obl *obls;
    uint32_t nobls;
    CFn **fns;
    uint32_t nfns;
    DCert *dcerts;
    uint32_t ndcerts;
    uint32_t *discharged; /* sorted HirId call ids (proof C.3a) */
    uint32_t ndischarged;
    bool nobounds;
    uint64_t seed;
    unsigned max_len;
    ProofTarget tgt;
    char prelude_sha256[65];
    uint32_t prelude_entries;
    uint32_t prelude_assumed;
    uint32_t prelude_tested;
    uint32_t bounds_elided;
    uint32_t bounds_guards;
} ProofResult;

struct ProofCx {
    Arena *ar;
    Interner *in;
    Diags *dg;
    Core *core;
    const ProofOpts *opt;
    ProofTarget tgt;
    struct Sema *sema;
    const struct HirUnit *unit;
    const struct SirUnit *sir;
    Fuel fuel;
    Obl *obls;
    uint32_t nobls;
    uint32_t cap_obls;
    CFn **fns;
    uint32_t nfns;
    uint32_t cap_fns;
    FnReq *fn_reqs;
    uint32_t nfn_reqs;
    uint32_t cap_fn_reqs;
    DCert *dcerts;
    uint32_t ndcerts;
    uint32_t cap_dcerts;
    uint32_t *discharged;
    uint32_t ndischarged;
    uint32_t cap_discharged;
    VarId next_var;
    bool quiet;      /* eager function collection: suppress policy diagnostics */
};

#define PROOF_DEFAULT_SEED    UINT64_C(0x5AFEC0DE5AFEC0DE)
#define PROOF_DEFAULT_MAX_LEN 16u
#define PROOF_DEFAULT_FUEL    UINT64_C(2000000)

void proof_prelude_hash(const char *argv0, char out[65]);
void proof_diag(ProofCx *pcx, unsigned code, Pos at, const char *fmt, ...);
void proof_opts_default(ProofOpts *o);
void proof_opts_from(ProofOpts *o, const void *driver_opts);
void proof_target_from(ProofTarget *pt, const struct TargetCfg *tcfg);
void proof_cx_init(ProofCx *pcx, Arena *ar, Interner *in, Diags *dg,
                   const ProofOpts *opt, ProofTarget tgt);
void proof_cx_free(ProofCx *pcx);
Obl *proof_cx_add_obl(ProofCx *pcx);
void proof_cx_add_fn(ProofCx *pcx, CFn *fn);
CFn *proof_cx_find_fn(const ProofCx *pcx, Sym name);
FnReq *proof_cx_add_fn_req(ProofCx *pcx, Sym fn_name);
const FnReq *proof_cx_find_fn_req(const ProofCx *pcx, Sym fn_name);
void proof_cx_add_dcert(ProofCx *pcx, DCert dc);
void proof_cx_mark_discharged(ProofCx *pcx, uint32_t call_id);
VarId proof_cx_fresh_var(ProofCx *pcx);
bool proof_fuel_step(ProofCx *pcx, Sym where, Pos at);

#endif
