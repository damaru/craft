// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46832.c
// tags: portable c99 needs-libc
// c-note: pow is hand-declared extern returning f64. The ternary is
// c-note: sequenced: the first pow(x, 2) decides the branch, and only
// c-note: the taken branch calls pow again, as in C. j is consumed by
// c-note: an empty test (it is unused in C too).
extern "C" {
    fn pow(x: f64, y: f64) -> f64;
}
fn foo(x: f64) -> void {
    var j: i32 = 0;
    var p1: f64 = pow(x, 2.0);
    if (p1 < 0.0) {
        var p2: f64 = pow(x, 2.0);
        j = (p2 - 0.5) as i32;
    } else {
        var p3: f64 = pow(x, 2.0);
        j = (p3 + 0.5) as i32;
    }
    if (j != 0) {
    } else {
    }
}
