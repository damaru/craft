// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/x.c
// tags: portable c89
// c-note: the one-line K&R definition is normalized (implicit int
// c-note: parameter and return).
fn f(m: i32) -> i32 {
    var s: i32 = 0;
    for (var i: i32 = 0; i < m; i += 1) {
        s += i;
    }
    return s;
}
