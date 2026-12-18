// q: Q76 Q122
// expect: E001 line 16
// expect: E017 line 23
// D10: an abstract type parameter `T` has no body-local region slots, so a
// generic body that stores its `T` parameter into a `T` field cannot hide a
// local borrow. Instantiating `stash` with `T = ref(a, i32)` and a borrow of a
// local makes the loan reach the outliving lifetime `a` (E017). Storing a
// local borrow directly into a field through a `mut` parameter is E001
// (§10.6 "Storing borrows through parameters").
struct Holder(T: type) { v: T }

fn stash(T: type, h: mut(Holder(T)), x: T) -> void { h.v = x; }

fn store(a: lifetime, h: mut(Holder(ref(a, i32)))) -> void {
    var local: i32 = 1;
    h.v = &local;
}

type RA(a: lifetime) = ref(a, i32);

fn bad(a: lifetime, h: mut(Holder(ref(a, i32)))) -> void {
    var local: i32 = 1;
    stash(RA(a), ^h, &local);
}

fn main() -> i32 { return 0; }
