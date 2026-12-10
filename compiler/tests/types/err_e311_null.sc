// expect: E311 line 6
// q: Q100
// An unannotated null has no pointer type to infer; a type annotation is
// needed.
fn f() -> void {
    var p = null;
}
