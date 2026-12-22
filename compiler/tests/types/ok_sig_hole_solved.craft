// mode: run
// exit: 0
// ISS-204 boundary: a hole in a private signature that the body does solve is
// still accepted and runnable.  The E311 the verifier now reports is only for
// a scheme variable left free after inference, never for a signature hole the
// body unified with a concrete type (spec/type-inference.md §2, §5).
fn f() -> ptr _ {
    var p: ptr i32 = null;
    return p;
}

fn main() -> i32 {
    var p: ptr i32 = f();
    if p != null { return 1; }
    return 0;
}
