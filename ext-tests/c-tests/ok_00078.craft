// source: refs/c-testsuite/tests/single-exec/00078.c
// tags: portable c89
// review: ok
fn f1(p: ptr c_char) -> i32 { unsafe {
    var c: c_char = *p;
    return (c as i32) + 1;
} }
fn main() -> i32 {
    var s: c_char = 1;
    var v: [1000]i32 = [0, ..];
    if (f1((&s) as ptr c_char) != 2) { return 1; }
    return 0;
}
