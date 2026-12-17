// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921013-1.c
// tags: portable c89
// c-note: the nested ternary is sequenced as if/else; f (implicit
// c-note: int return) gets an explicit return 0 for the fall-off.
fn f(x: i32, y: c_short) -> i32 {
    var z: c_long = 0;
    if ((y as i32) < 0) {
        if (x > 0) {
            z = x as c_long;
        } else {
            z = 0;
        }
    } else {
        z = y as c_long;
    }
    return 0;
}
