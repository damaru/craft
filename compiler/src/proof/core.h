#ifndef SC_PROOF_CORE_H
#define SC_PROOF_CORE_H

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"

/* Hash-consed Core IR for proof proofs, contracts, and property testing
 * (spec/rules.md §B, §C). Equal CId values denote alpha-equivalent nodes. */

typedef uint32_t CId;   /* 0 = none / invalid */
typedef uint32_t VarId; /* free variable id (law param, local) */

typedef struct Core Core;

typedef enum CTyKind {
    CTY_NONE = 0,
    CTY_BOOL,
    CTY_CHAR,
    CTY_UNIT,
    CTY_STR,
    CTY_INT,    /* lit = bits | (sgn ? 0x100: 0) */
    CTY_ARRAY,  /* lit = len, kid[0] = elem */
    CTY_SLICE,  /* kid[0] = elem */
    CTY_TUPLE,  /* kid[0..n-1] = elem types */
    CTY_STRUCT, /* name = struct sym, kid[0..n-1] = type args */
    CTY_ENUM,   /* name = enum sym, kid[0..n-1] = type args */
    CTY_PARAM,  /* name = param sym, lit = index (abstract type, proofs only) */
    CTY_PROP,   /* proposition type */
    CTY_FN      /* kid[0..n-2] = param types, kid[n-1] = return type */
} CTyKind;

typedef enum CKind {
    CK_NONE = 0,
    /* Type nodes (stored in the same hash-consed arena) */
    CK_TYPE,
    /* Expressions / terms */
    CK_LIT_INT,
    CK_LIT_BOOL,
    CK_LIT_CHAR,
    CK_LIT_STR,
    CK_VAR,         /* free variable: lit = VarId, name = source name */
    CK_BVAR,        /* de Bruijn index: lit = index */
    CK_PRIM,        /* op = COp, ty = result type, kid[0..n-1] = operands */
    CK_CAST,        /* ty = dest type, kid[0] = expr */
    CK_CALL,        /* name = fn sym, lit = n_targs, kid[0..lit-1] = targs, kid[lit..n-1] = args */
    CK_IF,          /* kid[0] = cond, kid[1] = then, kid[2] = else (0 if none) */
    CK_MATCH,       /* kid[0] = scrutinee, kid[1..n-1] = CK_ARM nodes */
    CK_ARM,         /* kid[0] = pat, kid[1] = body */
    CK_LET,         /* name = binder, lit = VarId, kid[0] = init, kid[1] = body */
    CK_TUPLE,       /* kid[0..n-1] = elements */
    CK_STRUCT,      /* name = struct sym, kid[0..n-1] = field values */
    CK_ARRAY,       /* kid[0..n-1] = elements */
    CK_VARIANT,     /* name = variant sym, lit = disc/tag, kid[0..n-1] = payload */
    CK_FIELD,       /* name = field sym, lit = field idx, kid[0] = base */
    CK_INDEX,       /* kid[0] = base, kid[1] = index */
    CK_SLICE_RANGE, /* kid[0] = base, kid[1] = lo, kid[2] = hi */
    CK_LEN,         /* kid[0] = base */
    CK_SIZEOF,      /* kid[0] = type */
    CK_ALIGNOF,     /* kid[0] = type */
    CK_OLD,         /* kid[0] = expr (entry snapshot in ensures, old-and-mut-contracts) */
    CK_CAST_EQ,     /* kid[0] = val, kid[1] = target ty, kid[2] = eq proof (proof-ergonomics) */
    CK_LAM,         /* name = param sym, kid[0] = param ty, kid[1] = body (de Bruijn) */
    CK_APP,         /* kid[0] = fn, kid[1] = arg */
    /* Patterns (inside CK_ARM) */
    CK_PAT_WILD,
    CK_PAT_VAR,     /* name = var sym, lit = VarId */
    CK_PAT_LIT,     /* kid[0] = lit node */
    CK_PAT_VARIANT, /* name = variant sym, lit = disc/tag, kid[0..n-1] = subpats */
    CK_PAT_TUPLE,   /* kid[0..n-1] = subpats */
    /* Propositions */
    CK_EQ,          /* kid[0] = ty, kid[1] = lhs, kid[2] = rhs */
    CK_HOLDS,       /* kid[0] = bool expr */
    CK_IMPL,        /* kid[0] = lhs prop, kid[1] = rhs prop */
    CK_FORALL,      /* name = var sym, kid[0] = var ty, kid[1] = body prop (de Bruijn) */
    CK_EXISTS,      /* name = var sym, kid[0] = var ty, kid[1] = body prop (de Bruijn) */
    /* Proof terms (spec/rules.md §C.2) */
    CK_REFL,        /* kid[0] = eq prop (optional / elaborated) */
    CK_REWRITE,     /* kid[0] = motive, kid[1] = eq proof h, kid[2] = target proof p */
    CK_ABSURD,      /* kid[0] = false/contradiction proof */
    CK_PLAM,        /* name = hyp sym, kid[0] = hyp prop, kid[1] = body proof */
    CK_PAPP,        /* kid[0] = proof fn, kid[1] = arg */
    CK_LEMMA,       /* name = law sym, kid[0..n-1] = args */
    CK_IH,          /* name = enclosing law sym, kid[0..n-1] = args */
    CK_CONSTH,      /* name = hyp sym, kid[0] = prop, kid[1] = proof, kid[2] = body */
    CK_TODO,        /* open proof hole */
    /* Function-body statements */
    CK_BLOCK,       /* kid[0..n-1] = stmts */
    CK_VARDECL,     /* name = var sym, lit = VarId, ty = var ty, kid[0] = init (0 if none) */
    CK_ASSIGN,      /* kid[0] = lhs, kid[1] = rhs */
    CK_WHILE,       /* kid[0] = cond, kid[1] = decreases (0 if none), kid[2] = body */
    CK_FORRANGE,    /* name = var sym, lit = VarId, kid[0] = lo, kid[1] = hi, kid[2] = body */
    CK_BREAK,
    CK_CONTINUE,
    CK_RETURN       /* kid[0] = value (0 if void) */
} CKind;

typedef enum COp {
    OP_NONE = 0,
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_REM, OP_NEG,
    OP_SHL, OP_SHR, OP_BAND, OP_BOR, OP_BXOR, OP_BNOT,
    OP_NOT, OP_LAND, OP_LOR,
    OP_EQ, OP_NE, OP_LT, OP_LE, OP_GT, OP_GE
} COp;

typedef enum CParamMode {
    PM_VALUE = 0,
    PM_REF   = 1,
    PM_MUT   = 2
} CParamMode;

typedef struct CNode {
    CKind k;
    CId ty;
    COp op;
    uint64_t lit;
    Sym name;
    uint32_t n;
    const CId *kid;
    Pos at;
} CNode;

typedef struct CEnumVariant {
    Sym name;
    uint64_t disc;
    CId *payload;
    uint32_t npayload;
} CEnumVariant;

typedef struct CEnumDecl {
    Sym name;
    CId underlying; /* 0 if default */
    CEnumVariant *variants;
    uint32_t nvariants;
} CEnumDecl;

typedef struct CStructField {
    Sym name;
    CId ty;
} CStructField;

typedef struct CStructDecl {
    Sym name;
    CStructField *fields;
    uint32_t nfields;
} CStructDecl;

typedef struct CFn {
    Sym name;
    Sym unit;
    CId *tparams;
    uint32_t ntp;
    VarId *params;
    Sym *pnames;
    CId *ptys;
    uint8_t *pmode; /* CParamMode */
    uint32_t np;
    CId ret;
    CId body;
    bool diverges;
    uint64_t body_hash;
} CFn;

Core *core_new(Arena *a, Interner *in);
void core_free(Core *c);
Arena *core_arena(Core *c);
Interner *core_interner(Core *c);

CId core_mk(Core *c, CKind k, CId ty, COp op, uint64_t lit, Sym name,
            const CId *kid, uint32_t n, Pos at);
CId core_mk_str(Core *c, const uint8_t *bytes, size_t len, Pos at);
const uint8_t *core_str_bytes(const Core *c, CId id, size_t *out_len);
const CNode *core_get(const Core *c, CId id);
uint32_t core_count(const Core *c);

/* Capture-free substitution and de Bruijn shifting. */
CId core_subst(Core *c, CId t, VarId v, CId by);
CId core_subst_bvar(Core *c, CId t, uint32_t idx, CId by);
CId core_shift(Core *c, CId t, int d, uint32_t cutoff);
bool core_has_var(const Core *c, CId t, VarId v);

/* Type constructors (core_ty.c). */
CId core_ty_prim(Core *c, CTyKind tk);
CId core_ty_int(Core *c, unsigned bits, bool sgn);
CId core_ty_array(Core *c, CId elem, uint64_t len);
CId core_ty_slice(Core *c, CId elem);
CId core_ty_tuple(Core *c, const CId *elems, uint32_t n);
CId core_ty_struct(Core *c, Sym name, const CId *targs, uint32_t n);
CId core_ty_enum(Core *c, Sym name, const CId *targs, uint32_t n);
CId core_ty_param(Core *c, Sym name, uint32_t idx);
CId core_ty_fn(Core *c, const CId *params, uint32_t np, CId ret);

CTyKind core_ty_kind(const Core *c, CId ty);
bool core_ty_is_int(const Core *c, CId ty, unsigned *bits, bool *sgn);
size_t core_ty_text(const Core *c, CId ty, char *buf, size_t cap);

/* Nominal declarations registered on Core for evaluator / printer. */
void core_reg_enum(Core *c, const CEnumDecl *d);
const CEnumDecl *core_find_enum(const Core *c, Sym name);
uint32_t core_enum_count(const Core *c);
const CEnumDecl *core_enum_at(const Core *c, uint32_t i);

void core_reg_struct(Core *c, const CStructDecl *d);
const CStructDecl *core_find_struct(const Core *c, Sym name);
uint32_t core_struct_count(const Core *c);
const CStructDecl *core_struct_at(const Core *c, uint32_t i);

/* S-expression printing (core_print.c, docs/core-format.md). */
void core_print_node(const Core *c, CId id, FILE *out);
void core_print_ty(const Core *c, CId ty, FILE *out);
void core_print_fn(const Core *c, const CFn *fn, FILE *out);

#endif
