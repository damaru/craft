#ifndef SC_SEMA_ENUM_UNDER_H
#define SC_SEMA_ENUM_UNDER_H

/* Q200 / ISS-207: what the layout model and the C emitter use as an enum's
   underlying type.

   An enum with `: T` has T.  Without `: T`, Q50 gives the by-count tag
   (u8/u16/u32) and no C-ABI promise, so this returns P_VOID and the by-count
   rule stays in charge.  The one case the by-count tag cannot express is a
   written discriminant outside C `int`: a C `enum` member there is not
   conforming C99 (6.7.2.2p2) and gcc warns under -Wpedantic.  For that case
   both the model and the emitter switch to the smallest fixed-width C integer
   type that holds every discriminant, with the sign of the values. */

#include "sema/types.h"

static inline PrimKind enum_under_from_discs(bool any, bool neg,
                                             uint64_t maxneg, uint64_t maxpos) {
    if (!any)
        return P_VOID;
    /* All values fit C `int` (the 32-bit int every supported target has):
       keep the old representation and the by-count tag. */
    if (neg) {
        if (maxneg <= UINT64_C(0x80000000) && maxpos <= UINT64_C(0x7fffffff))
            return P_VOID;
    } else if (maxpos <= UINT64_C(0x7fffffff)) {
        return P_VOID;
    }
    if (neg) {
        if (maxneg <= UINT64_C(128) && maxpos <= UINT64_C(127))
            return P_I8;
        if (maxneg <= UINT64_C(32768) && maxpos <= UINT64_C(32767))
            return P_I16;
        if (maxneg <= UINT64_C(0x80000000) && maxpos <= UINT64_C(0x7fffffff))
            return P_I32;
        return P_I64;
    }
    if (maxpos <= UINT64_C(0xff))
        return P_U8;
    if (maxpos <= UINT64_C(0xffff))
        return P_U16;
    if (maxpos <= UINT64_C(0xffffffff))
        return P_U32;
    return P_U64;
}

static inline PrimKind enum_under_prim_type(const TyHost *h, const Type *t) {
    const Type *u;
    bool any = false, neg = false;
    uint64_t maxneg = 0, maxpos = 0;
    uint32_t nv;

    if (!h || !t || t->kind != TY_ADT || !t->decl)
        return P_VOID;
    u = (h->enum_underlying) ? h->enum_underlying(h->self, t->decl) : NULL;
    if (u != NULL) {
        u = ty_prune(u);
        return u && u->kind == TY_PRIM ? (PrimKind)u->prim : P_VOID;
    }
    if (!h->nvariants || !h->variant_disc)
        return P_VOID;
    nv = h->nvariants(h->self, t->decl);
    for (uint32_t v = 0; v < nv; v++) {
        uint64_t bits, mag;
        bool n;

        if (!h->variant_disc(h->self, t->decl, v, &bits))
            continue;
        any = true;
        n = (int64_t)bits < 0;
        mag = n ? (uint64_t)0 - bits : bits;
        if (n) {
            neg = true;
            if (mag > maxneg)
                maxneg = mag;
        } else if (mag > maxpos) {
            maxpos = mag;
        }
    }
    return enum_under_from_discs(any, neg, maxneg, maxpos);
}

#endif
