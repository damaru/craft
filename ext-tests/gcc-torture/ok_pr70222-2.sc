// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70222-2.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: #if __CHAR_BIT__==8 && __SIZEOF_INT__==4 &&
// c-note: __SIZEOF_LONG_LONG__==8 resolved to the true branch;
// c-note: __attribute__((noinline, noclone)) dropped; -1ULL is
// c-note: spelled ~(0 as c_ulonglong).
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32) -> c_uint {
    var y: c_ulonglong = (~(0 as c_ulonglong)) >> (x as c_uint);
    var lo: c_uint = y as c_uint;
    return lo >> (31 as c_uint);
}
fn main() -> i32 {
    if (foo(15) != 1 || foo(32) != 1 || foo(33) != 0) {
        abort();
    }
    return 0;
}
