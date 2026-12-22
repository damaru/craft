// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920411-2.c
// tags: portable c89
// c-note: The uninitialised n/double x become 0/0.0. The local double
// c-note: named x (shadowing the function) is renamed xd. The ternary
// c-note: assignment is sequenced with if/else.
fn x() -> void {
    var n: i32 = 0;
    var xd: f64 = 0.0;
    var t: i32 = 0;
    if (xd < 1.0) {
        t = n;
    } else {
        t = n + 1;
    }
    n = t;
}
