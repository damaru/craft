// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr35390.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(n: i32) -> c_uint {
    var u: c_uint = (~n) as c_uint;
    return ~u;
}
fn main() -> i32 {
    if (foo(0) != (0 as c_uint)) {
        abort();
    }
    return 0;
}
