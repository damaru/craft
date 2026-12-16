#include "gfix.h"
#include "sema/dynobj.h"

/* M4c C10: the mode x receiver table of dyn_can_call (dynobj_call.c;
   generics.md §5, Requirement 24).

   dyn_ref calls only `self: ref`; dyn_mut `self: ref` and `self: mut`;
   dyn_own `self: ref`, `self: mut` when the binding is `var`, and
   `self: own`, which consumes the object.  `self: T` by value and an
   operation without a receiver are callable through no trait object. */

static void table(void) {
    static const SelfMode modes[] = { SELF_NONE, SELF_REF, SELF_MUT, SELF_OWN, SELF_VAL };
    static const DynKind kinds[] = { DYN_REF, DYN_MUT, DYN_OWN };
    uint32_t ki, mi;

    for (ki = 0; ki < 3; ki++)
        for (mi = 0; mi < 5; mi++) {
            DynKind k = kinds[ki];
            SelfMode op = modes[mi];
            bool want = false;
            bool got_run, got_var;

            if (k == DYN_REF)
                want = op == SELF_REF;
            else if (k == DYN_MUT)
                want = op == SELF_REF || op == SELF_MUT;
            else if (k == DYN_OWN)
                want = op == SELF_REF || op == SELF_OWN;
            got_run = dyn_can_call(k, false, op);
            got_var = dyn_can_call(k, true, op);
            CHECK(got_run == want);
            /* A `var` binding only changes the answer for dyn_own + self: mut. */
            if (k == DYN_OWN && op == SELF_MUT) {
                CHECK(!dyn_can_call(k, false, op));
                CHECK(dyn_can_call(k, true, op));
            } else {
                CHECK(got_var == got_run);
            }
        }
}

static void named_cases(void) {
    /* dyn_ref: shared only. */
    CHECK(dyn_can_call(DYN_REF, false, SELF_REF));
    CHECK(!dyn_can_call(DYN_REF, true, SELF_MUT));
    CHECK(!dyn_can_call(DYN_REF, true, SELF_OWN));
    /* dyn_mut: shared and exclusive; a `var` binding changes nothing. */
    CHECK(dyn_can_call(DYN_MUT, false, SELF_REF));
    CHECK(dyn_can_call(DYN_MUT, false, SELF_MUT));
    CHECK(!dyn_can_call(DYN_MUT, true, SELF_OWN));
    /* dyn_own: shared, consuming, and mut only on a var binding. */
    CHECK(dyn_can_call(DYN_OWN, false, SELF_REF));
    CHECK(!dyn_can_call(DYN_OWN, false, SELF_MUT));
    CHECK(dyn_can_call(DYN_OWN, true, SELF_MUT));
    CHECK(dyn_can_call(DYN_OWN, false, SELF_OWN));
    CHECK(dyn_can_call(DYN_OWN, true, SELF_OWN));
    /* A consuming call moves the payload: dyn_consumes is true only for
       dyn_own + self: own, and such a call is callable. */
    CHECK(dyn_consumes(DYN_OWN, SELF_OWN));
    CHECK(dyn_can_call(DYN_OWN, false, SELF_OWN));
    CHECK(!dyn_consumes(DYN_OWN, SELF_REF));
    CHECK(!dyn_consumes(DYN_OWN, SELF_MUT));
    CHECK(!dyn_consumes(DYN_MUT, SELF_OWN));
    CHECK(!dyn_consumes(DYN_REF, SELF_OWN));
    /* No receiver and a by-value receiver are callable through no kind. */
    CHECK(!dyn_can_call(DYN_REF, true, SELF_NONE));
    CHECK(!dyn_can_call(DYN_MUT, true, SELF_VAL));
    CHECK(!dyn_can_call(DYN_OWN, true, SELF_VAL));
}

int main(void) {
    table();
    named_cases();
    TEST_MAIN_END();
}
