#ifndef SC_PROOF_OBL_H
#define SC_PROOF_OBL_H

#include "base.h"
#include "intern.h"
#include "srcmap.h"
#include "core.h"

/* Proof obligations, discharge modes, assumption sets, and gate levels
 * (spec/rules.md §B, §C.6, §G.4.5). */

typedef enum OblOrigin {
    OR_LAW = 0,
    OR_ENSURES,
    OR_SAT_LAW,
    OR_SAT_REQ,
    OR_SAT_ENS,
    OR_CALL_REQ,
    OR_PRELUDE
} OblOrigin;

typedef enum Mode {
    MD_PROOF = 0,
    MD_TEST,
    MD_ASSUME,
    MD_AXIOM, /* prelude/laws.craft only (E116 elsewhere) */
    MD_CHECK,
    MD_STATIC,
    MD_RUNTIME,
    MD_COUNT
} Mode;

typedef enum Status {
    ST_PROVED = 0,
    ST_PROVED_PRELUDE,  /* proved using only prelude/laws.craft `by axiom` entries */
    ST_PROVED_ASSUMING,
    ST_TESTED,
    ST_ASSUMED,
    ST_AXIOM,           /* prelude/laws.craft `by axiom` */
    ST_CHECKED_BY,
    ST_RUNTIME,
    ST_OPEN,
    ST_FAILED
} Status;

typedef enum GateLevel {
    GL_NONE          = -1,
    GL_ASSUMED       = 0,
    GL_TESTED        = 1, /* runtime ranks as GL_TESTED (spec/rules.md §G.4.5) */
    GL_PROVED        = 2, /* accepts proved + proved (prelude axioms only) */
    GL_PROVED_STRICT = 3  /* requires empty assumption set (zero prelude axioms) */
} GateLevel;

typedef enum AssumeKind {
    AS_TESTED = 0,
    AS_ASSUMED,
    AS_CHECKED,
    AS_OPEN,
    AS_TERMINATION,
    AS_PRELUDE
} AssumeKind;

typedef struct Assume {
    AssumeKind kind;
    Sym name;
    Status st;
    const char *detail;
} Assume;

typedef struct AssumeSet {
    Assume *v;
    uint32_t n;
    uint32_t cap;
} AssumeSet; /* sorted, no duplicates */

typedef struct Fail {
    Sym law;
    const char *step;
    Pos at;
    const char *expected;
    const char *observed;
    const char **facts;
    uint32_t nfacts;
    const char **hyps;
    uint32_t nhyps;
    const char *fix;
    const char *counterex;
    uint64_t input_index;
} Fail;

typedef struct Obl {
    uint32_t id;
    OblOrigin origin;
    Mode mode;
    Sym name;
    const char *qname; /* <root-relative-path>::<name> (Q92) */
    Pos at;
    CId prop;
    CId proof;
    const void *src; /* HIR or SIR handle, adapter-owned */
    VarId *params;
    Sym *pnames;
    CId *ptys;
    uint32_t np;
    Status st;
    AssumeSet deps;
    const char *domain;
    const char *reason; /* for by assume("reason") or by check(name) */
    GateLevel level;
    Fail *fail;
    uint8_t main_only; /* "(main checker only)" until judge agrees */
} Obl;

typedef struct ProofCx ProofCx;

typedef struct ModeOps {
    Mode mode;
    const char *name;
    void (*run)(ProofCx *pcx, Obl *obl);
} ModeOps;

extern const ModeOps mode_ops[MD_COUNT];

GateLevel status_level(Status st);
GateLevel obl_level(const Obl *o);
const char *status_name(Status st);
const char *mode_name(Mode m);

void assume_add(Arena *a, AssumeSet *set, Assume item);
void assume_union(Arena *a, AssumeSet *dst, const AssumeSet *src);

#endif
