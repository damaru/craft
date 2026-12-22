// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr110600.c
// tags: portable c89
fn a(b: i32, c: i32) -> i32 {
    var r: i32 = 0;
    if ((b ^ c) < 0) {
        r = b;
    } else {
        r = b - c;
    }
    return r;
}
fn main() -> i32 {
    for (var e: i32 = 0; e != -1; e = a(e, 1)) {
    }
    return 0;
}
