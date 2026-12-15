// expect: E311 line 14 col 15
// expect: E311 line 16 col 13
// expect: E311 line 21 col 15
// ISS-204: a hole in a private signature that the body leaves unsolved is a
// hole the programmer must annotate, not an internal error.  sig.c prep_holes
// turns every HT_HOLE in a signature into a scheme variable and deliberately
// keeps it out of Infer's report_vars (it is generalized for M4), so a free
// scheme variable that escapes into an expression type reached hir_verify_core
// and aborted with "expression kind N has a non-ground type".  The verifier
// now reports E311 at the variable's origin (the hole) instead.
//
// The same fix covers the parameter hole: `x == null` puts the non-ground
// `ptr ?A` into the HX_LOCAL expression for x.
fn f() -> ptr _ { return null; }

fn g(x: ptr _) -> i32 {
    if x == null { return 1; }
    return 0;
}

fn h() -> ptr _ { return null; }

fn main() -> i32 { return 0; }
