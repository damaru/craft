// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33779-1.c
// tags: portable c89 needs-libc
extern "C" {
    fn abort() -> void;
}
fn foo(i: i32) -> i32 {
    var u: c_uint = (i + 1) as c_uint;
    var w: c_uint = u * (4 as c_uint);
    if (w == (0 as c_uint)) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    if (foo(1073741823) == 0) {
        abort();
    }
    return 0;
}
