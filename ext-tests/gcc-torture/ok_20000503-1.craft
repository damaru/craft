// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000503-1.c
// tags: portable c89 needs-libc
// c-note: ternary becomes an if expression into i32 r; sizeof(long) is
// c-note: sizeof(c_long) (usize) and the product converts to the c_ulong
// c-note: return type with as.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn sub(a: i32) -> c_ulong {
    var r: i32 = if (0 > a - 2) { 0 } else { a - 2 };
    return ((r as usize) * sizeof(c_long)) as c_ulong;
}
fn main() -> i32 {
    if (sub(0) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
