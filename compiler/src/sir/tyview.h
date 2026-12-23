#ifndef SC_SIR_TYVIEW_H
#define SC_SIR_TYVIEW_H

#include "base.h"
#include "sir.h"

/* the resolver's sema/hir.h consumer alias; repeated here so this header stands alone. */
typedef struct HirDef HirItem;

typedef enum { STK_INT, STK_FLOAT, STK_BOOL, STK_CHAR, STK_VOID, STK_PLAIN_ENUM, STK_ENUM, STK_STRUCT, STK_UNION,
               STK_TUPLE, STK_ARRAY, STK_SLICE, STK_SLICE_MUT, STK_STR, STK_REF, STK_MUT, STK_OWN, STK_GC, STK_PTR,
               STK_FN, STK_CLOSURE_REF, STK_CLOSURE_MUT, STK_CLOSURE_OWN, STK_CLOSURE_GC,
               STK_DYN_REF, STK_DYN_MUT, STK_DYN_OWN, STK_PARAM, STK_SCOPE_TOKEN,
               STK_HELD /* Held(a, T): treated as STK_MUT for slots, variance and loans (Q205) */ } SirTyKind;
typedef enum { SV_CO, SV_CONTRA, SV_INV, SV_BIV } SirVariance;
typedef enum { SRK_STATIC, SRK_PARAM, SRK_ELIDED } SirRegionKind;      /* body regions are per-occurrence: no inference kind */
typedef struct { uint8_t kind; uint8_t var; uint32_t id; } SirSlot;     /* id: lifetime-parameter index (SRK_PARAM) */
typedef enum { SRQ_COPY, SRQ_DROP, SRQ_SEND, SRQ_SYNC, SRQ_DEREF, SRQ_DEREF_MUT, SRQ_ZEROABLE } SirReq;
typedef struct TyView {
    void *cx;                                          /* includes the body's where-environment */
    SirTyKind (*kind)(void *cx, SirTy t);
    uint32_t (*nargs)(void *cx, SirTy t);              /* pointee / element / tuple elems / type args */
    SirTy (*arg)(void *cx, SirTy t, uint32_t i);
    uint32_t (*nfields)(void *cx, SirTy t);            /* struct, union */
    SirTy (*field)(void *cx, SirTy t, uint32_t i);
    uint32_t (*nvariants)(void *cx, SirTy t);
    uint32_t (*nvfields)(void *cx, SirTy t, uint32_t v);
    SirTy (*vfield)(void *cx, SirTy t, uint32_t v, uint32_t i);
    bool (*is_copy)(void *cx, SirTy t);                /* Q77 list, no_copy (Q184), where Copy(T) */
    bool (*needs_drop)(void *cx, SirTy t);             /* §9.8: own, Drop, aggregate; abstract T: true unless Copy */
    bool (*has_drop_sat)(void *cx, SirTy t);           /* direct Drop implementation of this head */
    bool (*gc_carrying)(void *cx, SirTy t);
    bool (*interior_mut)(void *cx, SirTy t);          /* closed list of §7.2 */
    bool (*sat)(void *cx, SirTy t, SirReq r);          /* implementation incl. where-env (generics req_resolve / req_builtin); Send/Sync: explicit `unsafe implement` only */
    uint32_t (*slots)(void *cx, SirTy t, SirSlot *out, uint32_t cap);        /* canonical order; borrowck */
    uint32_t (*drop_slots)(void *cx, SirTy t, uint8_t *mask, uint32_t cap);  /* 1 = drop-live slot; borrowck */
    void (*print)(void *cx, SirTy t, FILE *out);
} TyView;
struct CheckCx;   /* check/check.h */

const TyView *tyview_real(struct CheckCx *cx, const HirItem *fn);   /* ; slots, drop_slots wired by  */

#endif /* SC_SIR_TYVIEW_H */
