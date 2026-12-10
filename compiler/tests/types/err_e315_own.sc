// expect: E315 line 5
// q: Q120
// const(T) is rejected far enough out that ptr(const(T)) is allowed but
// own(const(T)) is not.
fn f(p: own const(i32)) -> void {
}
