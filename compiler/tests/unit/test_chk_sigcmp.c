/* M5c c15 unit checks: signature alpha equality
 * (src/check/sigcmp.c).  An implementation bound function must equal the
 * elided protocol signature up to a renaming of lifetime parameters;
 * subsumption (static for a named lifetime, extra/missing bounds, a changed
 * slot pattern) is rejected. */

#include <string.h>

#include "harness.h"
#include "check/sig.h"

static SigSlot sl(uint8_t kind, uint32_t idx) {
    SigSlot s;

    s.kind = kind;
    s.var = 0;
    s.idx = idx;
    return s;
}

static SirSig base_sig(void) {
    SirSig s;

    memset(&s, 0, sizeof s);
    return s;
}

static void test_equal_basic(void) {
    SirSig a = base_sig(), b = base_sig();

    CHECK(sig_alpha_equal(&a, &b));
    CHECK(!sig_alpha_equal(&a, NULL));
    CHECK(!sig_alpha_equal(NULL, &b));
    CHECK(!sig_alpha_equal(NULL, NULL));

    /* A plain value signature: no lifetimes and no slots. */
    a.nparam = 1;
    b.nparam = 1;
    CHECK(sig_alpha_equal(&a, &b));
    b.nparam = 2;
    CHECK(!sig_alpha_equal(&a, &b));
    b.nparam = 1;
    b.recv = 2;
    CHECK(!sig_alpha_equal(&a, &b));
    b.recv = 0;
    b.diverges = true;
    CHECK(!sig_alpha_equal(&a, &b));
    b.diverges = false;
    b.is_unsafe = true;
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_lifetime_renaming_and_permutation(void) {
    /* A: (ref(a), ref(b)) -> ref(a); B: (ref(x), ref(y)) -> ref(x) with
       x/y in either declaration order. */
    SigSlot as[2] = { sl(SG_LIFE, 0), sl(SG_LIFE, 1) };
    SigSlot bs[2] = { sl(SG_LIFE, 1), sl(SG_LIFE, 0) };
    SigSlot ar0 = sl(SG_LIFE, 0), br0 = sl(SG_LIFE, 1);
    SigSlots aps[2] = { { 1, &as[0] }, { 1, &as[1] } };
    SigSlots bps[2] = { { 1, &bs[0] }, { 1, &bs[1] } };
    SigSlots ar = { 1, &ar0 }, br = { 1, &br0 };
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 2; a.nparam = 2; a.pslots = aps; a.rslots = ar;
    b.nlife = 2; b.nparam = 2; b.pslots = bps; b.rslots = br;
    CHECK(sig_alpha_equal(&a, &b));

    /* Same slots but the result names the other lifetime: a different
       relation, not a renaming. */
    br0 = sl(SG_LIFE, 0);
    CHECK(!sig_alpha_equal(&a, &b));

    /* Repeated versus distinct lifetime occurrence is not a renaming. */
    as[1] = sl(SG_LIFE, 0);
    bs[1] = sl(SG_LIFE, 1);
    ar0 = sl(SG_LIFE, 0);
    br0 = sl(SG_LIFE, 1);
    CHECK(sig_alpha_equal(&a, &b));
    bs[1] = sl(SG_LIFE, 0);
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_slots_static_tparam_and_ranges(void) {
    SigSlot aps[3] = { sl(SG_LIFE, 0), sl(SG_TPARAM, 0), sl(SG_STATIC, 0) };
    SigSlot bps[3] = { sl(SG_LIFE, 0), sl(SG_TPARAM, 0), sl(SG_STATIC, 0) };
    SigSlots a_ps = { 3, aps }, b_ps = { 3, bps };
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 1; a.nparam = 1; a.pslots = &a_ps;
    b.nlife = 1; b.nparam = 1; b.pslots = &b_ps;
    CHECK(sig_alpha_equal(&a, &b));

    /* static does not subsume a named lifetime. */
    aps[2] = sl(SG_STATIC, 0);
    bps[2] = sl(SG_LIFE, 0);
    CHECK(!sig_alpha_equal(&a, &b));
    aps[2] = sl(SG_LIFE, 0);
    bps[2] = sl(SG_STATIC, 0);
    CHECK(!sig_alpha_equal(&a, &b));

    /* A type-parameter slot matches only the same index. */
    aps[2] = sl(SG_STATIC, 0);
    bps[2] = sl(SG_STATIC, 0);
    aps[1] = sl(SG_TPARAM, 1);
    CHECK(!sig_alpha_equal(&a, &b));
    aps[1] = sl(SG_TPARAM, 0);
    CHECK(sig_alpha_equal(&a, &b));

    /* Slot counts and kinds must match. */
    {
        SigSlots shorter = { 2, aps };

        b.pslots = &shorter;
        CHECK(!sig_alpha_equal(&a, &b));
        b.pslots = &b_ps;
    }
    bps[0] = sl(SG_STATIC, 0);
    CHECK(!sig_alpha_equal(&a, &b));
    bps[0] = sl(SG_LIFE, 0);

    /* Out-of-range lifetime indices are not equal to anything. */
    bps[0] = sl(SG_LIFE, 3);
    CHECK(!sig_alpha_equal(&a, &b));
    aps[0] = sl(SG_LIFE, 2);
    bps[0] = sl(SG_LIFE, 2);
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_lifetime_count(void) {
    SigSlot ps[1] = { sl(SG_LIFE, 0) };
    SigSlots ss = { 1, ps };
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 1; a.nparam = 1; a.pslots = &ss;
    b.nlife = 2; b.nparam = 1; b.pslots = &ss;
    CHECK(!sig_alpha_equal(&a, &b));    /* an extra lifetime parameter */
    b.nlife = 0;
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_bounds_equal_under_renaming(void) {
    SigSlot as[2] = { sl(SG_LIFE, 0), sl(SG_LIFE, 1) };
    SigSlot bs[2] = { sl(SG_LIFE, 1), sl(SG_LIFE, 0) };
    SigSlots aps[2] = { { 1, &as[0] }, { 1, &as[1] } };
    SigSlots bps[2] = { { 1, &bs[0] }, { 1, &bs[1] } };
    SigBound ab[1], bb[1];
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 2; a.nparam = 2; a.pslots = aps;
    b.nlife = 2; b.nparam = 2; b.pslots = bps;
    /* A: b: a (1 outlives 0); slots map A0->B1, A1->B0, so B needs 0:1. */
    ab[0].longer = 1; ab[0].shorter = 0;
    bb[0].longer = 0; bb[0].shorter = 1;
    a.bound = ab; a.nbound = 1;
    b.bound = bb; b.nbound = 1;
    CHECK(sig_alpha_equal(&a, &b));

    /* A reversed bound is a different relation. */
    bb[0].longer = 1; bb[0].shorter = 0;
    CHECK(!sig_alpha_equal(&a, &b));

    /* A bound present in one signature only (subsumption) is rejected. */
    b.nbound = 0;
    CHECK(!sig_alpha_equal(&a, &b));
    a.nbound = 0;
    b.nbound = 1;
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_implied_bounds(void) {
    SigSlot ps[1] = { sl(SG_LIFE, 0) };
    SigSlots ss = { 1, ps };
    SigBound aimp[1], bimp[1];
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 1; a.nparam = 1; a.pslots = &ss;
    b.nlife = 1; b.nparam = 1; b.pslots = &ss;
    aimp[0].longer = 0; aimp[0].shorter = 0;
    bimp[0].longer = 0; bimp[0].shorter = 0;
    a.implied = aimp; a.nimplied = 1;
    b.implied = bimp; b.nimplied = 1;
    CHECK(sig_alpha_equal(&a, &b));
    b.nimplied = 0;
    CHECK(!sig_alpha_equal(&a, &b));
    a.nimplied = 0;
    b.nimplied = 1;
    CHECK(!sig_alpha_equal(&a, &b));
}

static void test_bound_only_lifetimes(void) {
    /* No slots mention the two lifetimes; only a declared bound does.
       Renaming with the swap (0<->1) preserves the relation. */
    SigBound ab[1], bb[1];
    SirSig a = base_sig(), b = base_sig();

    a.nlife = 2; b.nlife = 2;
    ab[0].longer = 1; ab[0].shorter = 0;
    bb[0].longer = 0; bb[0].shorter = 1;
    a.bound = ab; a.nbound = 1;
    b.bound = bb; b.nbound = 1;
    CHECK(sig_alpha_equal(&a, &b));

    /* A different relation is rejected: a self-bound is not b: a. */
    bb[0].longer = 0; bb[0].shorter = 0;
    CHECK(!sig_alpha_equal(&a, &b));

    /* An unused lifetime that appears in no bound is free to rename. */
    a.nbound = 0; b.nbound = 0;
    a.nlife = 3; b.nlife = 3;
    CHECK(sig_alpha_equal(&a, &b));
}

static void test_null_slot_arrays(void) {
    SirSig a = base_sig(), b = base_sig();

    a.nparam = 1;
    b.nparam = 1;
    CHECK(sig_alpha_equal(&a, &b));    /* both have no slot table: zero slots */
    a.nbound = 1;
    CHECK(!sig_alpha_equal(&a, &b));   /* nbound > 0 with NULL bound */
}

int main(void) {
    test_equal_basic();
    test_lifetime_renaming_and_permutation();
    test_slots_static_tparam_and_ranges();
    test_lifetime_count();
    test_bounds_equal_under_renaming();
    test_implied_bounds();
    test_bound_only_lifetimes();
    test_null_slot_arrays();
    TEST_MAIN_END();
}
