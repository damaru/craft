// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990923-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: mask/value are built by multiplication ((0xffff / 0xabcd) *
// c-note: 65536) because large literals are rejected with E313; the
// c-note: #define macros become locals.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(x: c_long) -> c_long {
    var mask: c_long = (65535 as c_long) * 65536;
    var value: c_long = (43981 as c_long) * 65536;
    if ((x & mask) == value) {
        return x & (65535 as c_long);
    }
    return 1;
}
fn main() -> i32 {
    var value: c_long = (43981 as c_long) * 65536;
    if (foo(value) != 0 || foo(0) != 1) {
        abort();
    }
    exit(0);
    return 0;
}
