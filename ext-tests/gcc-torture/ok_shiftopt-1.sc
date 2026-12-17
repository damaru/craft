// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/shiftopt-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: the #ifndef __OPTIMIZE__ definition of link_error (calling
// c-note: abort) is kept unconditionally; the extern link_error
// c-note: declaration is dropped. ~0 on c_uint is spelled ~(0 as
// c_uint).
extern "C" {
    fn abort() -> void;
}
fn link_error() -> void {
    abort();
}
fn utest(x: c_uint) -> void {
    if ((x >> 0) != x) {
        link_error();
    }
    if ((x << 0) != x) {
        link_error();
    }
    if (((0 as c_uint) << x) != (0 as c_uint)) {
        link_error();
    }
    if (((0 as c_uint) >> x) != (0 as c_uint)) {
        link_error();
    }
    if (((~(0 as c_uint)) >> x) != (~(0 as c_uint))) {
        link_error();
    }
}
fn stest(x: i32) -> void {
    if ((x >> 0) != x) {
        link_error();
    }
    if ((x << 0) != x) {
        link_error();
    }
    if ((0 << x) != 0) {
        link_error();
    }
    if ((0 >> x) != 0) {
        link_error();
    }
}
fn main() -> i32 {
    utest(9 as c_uint);
    utest(0 as c_uint);
    stest(9);
    stest(0);
    return 0;
}
