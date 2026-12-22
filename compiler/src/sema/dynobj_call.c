#include "sema/dynobj.h"

/* generics C03: the mode x receiver table of generics.md §5 (Requirement 24).

   Through dyn_ref(a, R) only `self: ref(T)` operations may be called; through
   dyn_mut(a, R) `self: ref(T)` and `self: mut(T)`; through dyn_own(R)
   `self: ref(T)`, `self: mut(T)` when the binding is `var`, and `self: own(T)`,
   which consumes the object. Forming an object is allowed even when its mode
   cannot call some operation; the call is E003 (reported by the caller). */

bool dyn_can_call(DynKind m, bool binding_is_var, SelfMode op) {
    switch (m) {
    case DYN_REF:
        return op == SELF_REF;
    case DYN_MUT:
        return op == SELF_REF || op == SELF_MUT;
    case DYN_OWN:
        return op == SELF_REF || op == SELF_OWN ||
               (op == SELF_MUT && binding_is_var);
    }
    return false;
}
