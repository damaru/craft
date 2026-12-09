#include "harness.h"
#include "sema/pat.h"
#include "sema/types.h"

#include <string.h>

int main(void) {
    PrimKind k;

    /* names round-trip, and unknown names are rejected */
    for (unsigned i = 0; i < (unsigned)P_COUNT; i++) {
        const char *n = prim_name((PrimKind)i);

        CHECK(n != NULL);
        CHECK(prim_by_name(n, strlen(n), &k));
        CHECK_EQ_INT((int)k, (int)i);
    }
    CHECK(!prim_by_name("nope", 4, &k));
    CHECK(!prim_by_name("", 0, &k));

    /* exact two's complement limits */
    CHECK(prim_fits(P_I8, true, 128));
    CHECK(!prim_fits(P_I8, true, 129));
    CHECK(prim_fits(P_I8, false, 127));
    CHECK(!prim_fits(P_I8, false, 128));
    CHECK(prim_fits(P_I16, true, 32768));
    CHECK(!prim_fits(P_I16, true, 32769));
    CHECK(prim_fits(P_I32, false, 2147483647ULL));
    CHECK(!prim_fits(P_I32, false, 2147483648ULL));
    CHECK(prim_fits(P_I64, true, (uint64_t)1 << 63));
    CHECK(!prim_fits(P_I64, true, ((uint64_t)1 << 63) + 1));

    /* unsigned */
    CHECK(prim_fits(P_U8, false, 255));
    CHECK(!prim_fits(P_U8, false, 256));
    CHECK(prim_fits(P_U16, false, 65535));
    CHECK(!prim_fits(P_U16, false, 65536));
    CHECK(prim_fits(P_U32, false, 4294967295ULL));
    CHECK(!prim_fits(P_U32, false, 4294967296ULL));
    CHECK(prim_fits(P_U64, false, ~(uint64_t)0));

    /* C99 minimum ranges for the target-dependent types */
    CHECK_EQ_INT((int)prim_bits_min(P_ISIZE), 16);
    CHECK_EQ_INT((int)prim_bits_min(P_USIZE), 16);
    CHECK(prim_fits(P_USIZE, false, 65535));
    CHECK(!prim_fits(P_USIZE, false, 65536));
    CHECK(prim_fits(P_ISIZE, true, 32768));
    CHECK(!prim_fits(P_ISIZE, true, 32769));
    CHECK(prim_fits(P_C_INT, false, 32767));
    CHECK(!prim_fits(P_C_INT, false, 32768));
    CHECK(prim_fits(P_C_LONG, false, 2147483647ULL));
    CHECK(!prim_fits(P_C_LONG, false, 2147483648ULL));

    /* sign classification: only integer types count */
    CHECK(prim_is_signed(P_I8));
    CHECK(!prim_is_signed(P_U8));
    CHECK(!prim_is_signed(P_BOOL));
    CHECK(!prim_is_signed(P_F32));

    /* ty_is_signed over primitives */
    {
        Type p;

        memset(&p, 0, sizeof p);
        p.kind = TY_PRIM;
        p.prim = P_I32;
        CHECK(ty_is_signed(&p));
        p.prim = P_U32;
        CHECK(!ty_is_signed(&p));
        p.prim = P_F64;
        CHECK(!ty_is_signed(&p));
        CHECK(!ty_is_signed(NULL));
    }

    /* bias orders signed keys above unsigned ones */
    {
        Type si8, ui8;

        memset(&si8, 0, sizeof si8);
        memset(&ui8, 0, sizeof ui8);
        si8.kind = TY_PRIM;
        si8.prim = P_I8;
        ui8.kind = TY_PRIM;
        ui8.prim = P_U8;

        CHECK_EQ_INT((int)(pat_bias(&ui8, false, 0) < pat_bias(&ui8, false, 1)), 1);
        CHECK_EQ_INT((int)(pat_bias(&si8, true, 128) < pat_bias(&si8, true, 1)), 1);
        CHECK_EQ_INT((int)(pat_bias(&si8, true, 1) < pat_bias(&si8, false, 0)), 1);
    }

    TEST_MAIN_END()
}
