// source: refs/c-testsuite/tests/single-exec/00138.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: A(M, "hi") expands to M("hi") and then to "hi"; a[1] is the byte
// 'i'; the ternary is written as an early return
fn main() -> i32 {
    var a: str = "hi";
    if (a[1] as i32 != ('i' as c_char) as i32) { return 1; }
    return 0;
}