#ifndef SC_SEMA_TYPES_H
#define SC_SEMA_TYPES_H

#include "base.h"
#include "arena.h"
#include "intern.h"
#include "srcmap.h"
#include "sema/tcfg.h"

typedef enum PrimKind {
    P_I8, P_I16, P_I32, P_I64, P_U8, P_U16, P_U32, P_U64, P_ISIZE, P_USIZE,
    P_C_CHAR, P_C_SCHAR, P_C_UCHAR, P_C_SHORT, P_C_USHORT, P_C_INT, P_C_UINT,
    P_C_LONG, P_C_ULONG, P_C_LLONG, P_C_ULLONG, P_C_SSIZE,
    P_F32, P_F64, P_BOOL, P_CHAR, P_VOID, P_COUNT
} PrimKind;

typedef enum TyKind {
    TY_ERR, TY_PRIM, TY_STR,
    TY_PTR, TY_CONST,                 /* ptr(T), const(T) (only as a ptr pointee, E315) */
    TY_OWN, TY_GC, TY_REF, TY_MUT,    /* closures are these applied to TY_FN (Q123) */
    TY_SLICE, TY_SLICE_MUT, TY_ARRAY, TY_TUPLE, TY_FN,
    TY_ADT,                           /* struct, enum or union declaration plus arguments */
    TY_DYN,                           /* dyn_ref / dyn_mut / dyn_own: built by generics */
    TY_PARAM,                         /* type parameter: built by generics */
    TY_VEC, TY_MASK,                  /* vec(T, N) (elem = T, len = N), mask(N) (len = N); Q202 */
    TY_VAR,                           /* inference variable, never shared structurally */
    TY_COUNT
} TyKind;

typedef enum RegionKind { RG_STATIC, RG_ELIDED, RG_NAMED, RG_INFER } RegionKind;
typedef struct Region { RegionKind k; Sym name; uint32_t idx; } Region;   /* interned: pointer equality */

typedef enum ConstKind { CONST_VAL, CONST_PARAM, CONST_NEUTRAL, CONST_VAR } ConstKind;   /* not CtKind/CT_*: the resolver's ct/value.h owns CtKind, proof uses PT_* */
typedef struct ConstTerm {            /* array length and const arguments; interned */
    ConstKind k; uint64_t val;        /* CONST_VAL */
    const void *decl; uint32_t idx;   /* CONST_PARAM: the const parameter */
    uint64_t nf_hash;                 /* CONST_NEUTRAL: hash of the written normal form (rules.md G.5.3) */
} ConstTerm;

typedef enum VarKind { VK_GENERAL, VK_INT, VK_FLOAT } VarKind;
typedef struct TyVar { uint32_t id; VarKind vk; const struct Type *bound; Pos origin; bool scheme; } TyVar;

enum { TF_HAS_VAR = 1, TF_HAS_PARAM = 2, TF_HAS_ERR = 4, TF_HAS_REGION = 8 /* a non-elided region occurs */ };
enum { FN_VARIADIC = 1 };
typedef enum DynKind { DYN_REF, DYN_MUT, DYN_OWN } DynKind;
enum { DB_SEND = 1, DB_SYNC = 2 };    /* TY_DYN bound bits, stored in aux above the DynKind (aux = k | bits << 2); a `R + a` lifetime bound is TY_DYN.rg (generics request R4) */

typedef struct Type Type;
struct Type {
    uint8_t kind;                     /* TyKind */
    uint8_t prim;                     /* PrimKind when TY_PRIM */
    uint8_t aux;                      /* TY_FN: FN_* flags; TY_DYN: DynKind | bound bits */
    uint8_t pad;
    uint16_t flags;                   /* TF_* */
    uint16_t nrg;                     /* number of lifetime arguments (TY_ADT) */
    uint16_t nct;                     /* number of const arguments (TY_ADT) */
    uint32_t id;                      /* dense, creation order */
    uint32_t n;                       /* TY_TUPLE elems, TY_FN params, TY_ADT/TY_DYN type arguments */
    const Type *elem;                 /* pointee, element, FN result */
    const Type *const *kids;          /* tuple elems, fn params, adt/dyn args */
    const Region *rg;                 /* REF MUT SLICE SLICE_MUT STR DYN; NULL otherwise */
    const Region *const *rgs;         /* ADT lifetime arguments */
    const ConstTerm *const *cargs;    /* ADT const arguments (Requirement 47) */
    const ConstTerm *len;             /* TY_ARRAY */
    const void *decl;                 /* ADT: HirItem*, PARAM: parameter decl, DYN: protocol decl */
    uint32_t idx;                     /* TY_PARAM position */
    const Type *shape;                /* same type with every region elided; self when none */
    TyVar *var;                       /* TY_VAR */
};

typedef struct TyCtx TyCtx;

/* what the typer must know about declarations; filled by typeck adt_host.c, faked in unit tests */
enum { ADF_STRUCT = 1, ADF_ENUM = 2, ADF_UNION = 4, ADF_NO_COPY = 8, ADF_HAS_DROP = 16,
       ADF_OPAQUE = 32, ADF_INTRINSIC_ZEROABLE = 64, ADF_NONEXH_OUTSIDE = 128,
       ADF_CINCLUDE = 1024,
       ADF_GC_CARRYING = 256 /* Dyn, DynList, DynMap, DynFn, HostObj, DynStr of std/dyn (Requirement 48) */,
       ADF_HELD = 512 /* prelude Held(a, T): no data, not Copy, no drop (Q205) */ };
typedef struct TyHost {
    void *self;
    uint32_t (*flags)(void *self, const void *decl, const void *from_unit);
    Sym      (*name)(void *self, const void *decl);
    uint32_t (*nfields)(void *self, const Type *adt);                      /* struct, union */
    const Type *(*field)(void *self, const Type *adt, uint32_t i);         /* arguments substituted */
    Sym      (*field_name)(void *self, const void *decl, uint32_t i);
    uint32_t (*nvariants)(void *self, const void *decl);
    Sym      (*variant_name)(void *self, const void *decl, uint32_t v);
    uint32_t (*variant_nfields)(void *self, const Type *adt, uint32_t v);  /* void payloads erased */
    const Type *(*variant_field)(void *self, const Type *adt, uint32_t v, uint32_t i);
    const Type *(*enum_underlying)(void *self, const void *decl);                  /* `: T` or NULL (Q200) */
    bool     (*variant_disc)(void *self, const void *decl, uint32_t v, uint64_t *bits); /* discriminant bits; false without `: T`/`= e` */
    /* Layout: declaration pragmas and pragma(align) value. The
       PR_PACKED/PR_ALIGN bits share their values with LP_PACKED/LP_ALIGN. */
    uint32_t (*pragmas)(void *self, const void *decl);
    uint64_t (*align)(void *self, const void *decl);
    /* A06: declared name of a type or const parameter, for `ty_fmt`; NULL or
       symbol 0 falls back to `#idx`. */
    Sym      (*param_name)(void *self, const void *decl, uint32_t idx);
} TyHost;

TyCtx *tyctx_new(Arena *a, Interner *names);
void tyctx_free(TyCtx *tc);
void tyctx_set_host(TyCtx *tc, const TyHost *h);
const TyHost *tyctx_host(const TyCtx *tc);
const char *tyctx_sym_str(const TyCtx *tc, Sym s);   /* interned spelling; "" for 0 */
const char *tyctx_param_name(const TyCtx *tc, const void *decl, uint32_t idx);   /* or "#idx" */

/* generics request R3: one Copy/Zeroable implementation. traits.c asks the oracle for a TY_PARAM leaf
   (answer from the where-environment of the current generic body); without an oracle a param is
   neither Copy nor Zeroable. */
typedef enum ParamQ { PQ_COPY, PQ_ZEROABLE, PQ_NEEDS_DROP, PQ_PLAIN } ParamQ;
typedef bool (*ParamOracle)(void *self, const Type *param, ParamQ q);
void tyctx_set_param_oracle(TyCtx *tc, ParamOracle f, void *self);
Arena *tyctx_arena(const TyCtx *tc);

const Region *region_static(TyCtx *tc);
const Region *region_elided(TyCtx *tc);
const Region *region_named(TyCtx *tc, Sym name, uint32_t idx);
const ConstTerm *cterm_val(TyCtx *tc, uint64_t v);
const ConstTerm *cterm_param(TyCtx *tc, const void *decl, uint32_t idx);
const ConstTerm *cterm_neutral(TyCtx *tc, uint64_t nf_hash);
/* A fresh const inference variable and its binding (Q205). Variables are
   uninterned, identified by pointer; cterm_prune follows bindings and
   cterm_bind records one. */
const ConstTerm *cterm_var(TyCtx *tc);
const ConstTerm *cterm_prune(const TyCtx *tc, const ConstTerm *t);
bool cterm_bind(TyCtx *tc, const ConstTerm *var, const ConstTerm *to);
/* Substitute const parameters through the normal form: a composite neutral
   term (Q205 arithmetic) is rebuilt from the substituted operands. */
typedef const ConstTerm *(*CtLookup)(void *ctx, const void *decl, uint32_t idx);
const ConstTerm *cterm_subst(TyCtx *tc, const ConstTerm *t, CtLookup fn, void *ctx);
const ConstTerm *cterm_subst_idx(TyCtx *tc, const ConstTerm *t,
                                 const ConstTerm *const *consts, uint32_t n);
typedef enum CtOp { CTO_ADD, CTO_SUB, CTO_MUL, CTO_DIV, CTO_REM } CtOp;
/* Q205: fold two values, else the polynomial normal form (+ - *) or an opaque neutral node (/ %);
   returns NULL and sets *err (E300) on overflow or division by zero of two values. cterm_arith.c */
const ConstTerm *cterm_arith(TyCtx *tc, CtOp op, const ConstTerm *a, const ConstTerm *b, unsigned *err);
/* A06: the written normal form of a neutral term, rendered by cterm_arith.c from its
   side table; NULL when the term was interned without that table. */
const char *cterm_neutral_str(const TyCtx *tc, const ConstTerm *t);

const Type *ty_prim(TyCtx *tc, PrimKind p);
const Type *ty_err(TyCtx *tc);
const Type *ty_str(TyCtx *tc, const Region *r);
const Type *ty_ptr(TyCtx *tc, const Type *elem);
const Type *ty_const(TyCtx *tc, const Type *elem);
const Type *ty_own(TyCtx *tc, const Type *elem);
const Type *ty_gc(TyCtx *tc, const Type *elem);
const Type *ty_ref(TyCtx *tc, const Region *r, const Type *elem);
const Type *ty_mut(TyCtx *tc, const Region *r, const Type *elem);
const Type *ty_slice(TyCtx *tc, const Region *r, const Type *elem, bool is_mut);
const Type *ty_array(TyCtx *tc, const Type *elem, const ConstTerm *len);
const Type *ty_tuple(TyCtx *tc, const Type *const *elems, uint32_t n);          /* n >= 2 */
const Type *ty_fn(TyCtx *tc, const Type *const *params, uint32_t n, const Type *ret, uint8_t fnflags);
const Type *ty_adt(TyCtx *tc, const void *decl, const Type *const *args, uint32_t n,
                   const Region *const *rgs, uint32_t nrg,
                   const ConstTerm *const *cargs, uint32_t nct);
const Type *ty_param(TyCtx *tc, const void *decl, uint32_t idx);                 /* generics */
const Type *ty_dyn(TyCtx *tc, DynKind k, const void *req, const Type *const *args, uint32_t n,
                   const Region *r, uint8_t bounds);                             /* generics */
const Type *ty_var(TyCtx *tc, VarKind vk, Pos origin, bool scheme);              /* fresh each call */
const Type *ty_vec(TyCtx *tc, const Type *lane, const ConstTerm *n);             /* Q202; validity (E330) is checked by ty_ctor.c */
const Type *ty_mask(TyCtx *tc, const ConstTerm *n);

const Type *ty_prune(const Type *t);                          /* follow bound variables */
const Type *ty_zonk(TyCtx *tc, const Type *t);                /* rebuild with every bound var replaced */
bool ty_occurs(const Type *var, const Type *t);

typedef struct TySubst { const Type *const *types; uint32_t ntypes;
                         const Region *const *rgs; uint32_t nrgs;
                         const ConstTerm *const *consts; uint32_t nconsts; } TySubst;
const Type *ty_subst(TyCtx *tc, const Type *t, const TySubst *s);   /* TY_PARAM by idx; used by typeck for Option(T) and by generics */

bool ty_is_prim(const Type *t, PrimKind p);
bool ty_is_int(const Type *t);        /* fixed-width, usize, isize, c_* (not bool, char) */
bool ty_is_signed(const Type *t);
bool ty_is_float(const Type *t);
bool ty_is_numeric(const Type *t);
bool ty_is_plain_value(const Type *t);   /* Q100: outermost constructor not own/ref/mut/slice/str/ptr/gc/dyn/fn */
bool ty_is_closure(const Type *t);       /* REF/MUT/OWN/GC whose pointee is TY_FN */

unsigned prim_bits_min(PrimKind p);      /* C99 minimum width for usize/isize/c_* (Q83, §4.1) */
bool prim_is_signed(PrimKind p);
bool prim_fits(PrimKind p, bool neg, uint64_t mag);   /* C99 minimum literal range check */
bool prim_fits_tcfg(PrimKind p, bool neg, uint64_t mag, const TargetCfg *cfg);
/* literal range check against the target's width when a target is known */
bool prim_by_name(const char *s, size_t n, PrimKind *out);
const char *prim_name(PrimKind p);

const char *ty_kind_name(TyKind k);   /* tykind.c */
void ty_fmt(const TyCtx *tc, const Type *t, FILE *out);
size_t ty_str_buf(const TyCtx *tc, const Type *t, char *buf, size_t n);   /* truncating */

#endif
