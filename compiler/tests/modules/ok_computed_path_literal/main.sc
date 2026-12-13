// q: Q168
// §3.3: the include argument may be a computed str, evaluated at compile time.
const P: str(static) = "dep.sc";
const Q = "dep2.sc";
include(P);
include(Q);
fn f() -> i32 { return A + B; }
