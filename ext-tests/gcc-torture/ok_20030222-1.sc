// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030222-1.c
// tags: portable c89 needs-cpp needs-libc gcc-ext
// c-note: #include <limits.h> resolved by hand: INT_MIN is -2147483648, so
// c-note: val = INT_MIN + 1 = -2147483647; val is const since never assigned.
// c-note: the empty inline asm that copies x to i is replaced by i = x as i32;
// c-note: volatile is dropped; pointer store is inside unsafe.
const VAL: i32 = -2147483647;
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn ll_to_int(x: c_longlong, p: ptr i32) -> void {
    var i: i32 = x as i32;
    unsafe {
        *p = i;
    }
}
fn main() -> i32 {
    var i: i32 = 0;
    ll_to_int(VAL as c_longlong, (&i) as ptr i32);
    if (i != VAL) {
        abort();
    }
    exit(0);
    return 0;
}
