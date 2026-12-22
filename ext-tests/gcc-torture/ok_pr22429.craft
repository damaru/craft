// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22429.c
// tags: portable c89 needs-libc needs-cpp
// c-note: N = 1 << (sizeof(int) * __CHAR_BIT__ - 2) is folded to the
// c-note: literal 1 << 30 (sizeof(int) is taken as 4 and __CHAR_BIT__
// c-note: as 8); the sizeof-expression form is avoided.
extern "C" {
    fn abort() -> void;
}
const N: i32 = 1073741824;
fn f(n: i32) -> i32 {
    if (-N <= n && n <= N - 1) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (f(N) != 0) {
        abort();
    }
    return 0;
}
