// mode: run
// q: Q93
// M4b B31 CB-5 / ISS-678: a requirement operation is reachable unqualified
// inside a body constrained by `where Talk(T)` when no other name in scope
// has that spelling (generics.md §4, Q93); the qualified `Talk.speak(&x)`
// form is tested by ok_qualified_op_user_requirement.
requirement Talk(T: type) { fn speak(self: ref(T)) -> i32; }
fn f(T: type, x: T) -> i32 where Talk(T) { return speak(&x); }
fn main() -> i32 { return 0; }
