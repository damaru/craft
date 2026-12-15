// q: Q168 Q2
// §3.3 and E2g: an include argument may be a literal relative path, a path
// into a subdirectory, or a computed `str` evaluated at compile time (both
// the annotated `str(static)` const and the inferred const).
include("dep.sc");
const P: str(static) = "lib/helper.sc";
const Q = "lib/more.sc";
include(P);
include(Q);

fn f() -> i32 {
    return A + helper() + more();
}
