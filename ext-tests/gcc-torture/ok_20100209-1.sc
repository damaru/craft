// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100209-1.c
// tags: portable c99 needs-libc
// c-note: sizeof(long long) > sizeof(int) resolved by hand (8 > 4, condition kept
// c-note: as the direct call check). bar's parameter named foo renamed v.
extern "C" {
    fn abort() -> void;
}
fn bar(v: i32) -> i32 {
    var uv: c_ulonglong = v as c_ulonglong;
    return (uv / (8 as c_ulonglong)) as i32;
}
fn main() -> i32 {
    if (bar(0 - 1) != 0 - 1) {
        abort();
    }
    return 0;
}
