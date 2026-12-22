// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031214-1.c
// tags: portable c89 needs-libc
// c-note: the anonymous struct g gets the name gg_t; g is never written
// c-note: after initialisation; it is a var because a float field in
// c-note: a const initializer fails E603; the k global is written
// c-note: inside unsafe; j is declared outside the loop as in C so b(&j)
// c-note: after the loop still sees it; the ternary max is an if/else.
struct gg_t { a: f64, n: [2]i32 }
var g: gg_t = gg_t { a: 0.0, n: [1, 2] };
var k: i32 = 0;
fn b(j: ptr i32) -> void {
}
fn main() -> i32 {
    var j: i32 = 0;
    while (j < 2) {
        unsafe {
            if (k > g.n[j]) {
            } else {
                k = g.n[j];
            }
        }
        j += 1;
    }
    unsafe {
        k += 1;
    }
    b((&j) as ptr i32);
    return 0;
}
