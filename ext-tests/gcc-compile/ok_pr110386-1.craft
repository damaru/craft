// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110386-1.c
// tags: portable c89
// c-note: int c = c < 0 ? c : -c reads the uninitialised local in
// c-note: C; c is zero-initialised here, so the ternary yields 0
// c-note: and -c keeps it 0.
fn f(a: i32) -> i32 {
    var c: i32 = 0;
    if (c < 0) {
        c = c;
    } else {
        c = 0 - c;
    }
    c = 0 - c;
    var b: c_uint = c as c_uint;
    var t: c_uint = b * (a as c_uint);
    return (t * t) as i32;
}
