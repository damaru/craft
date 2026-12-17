// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr57124.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped and the -fno-strict-
// c-note: overflow dg option is noted: x6 = x3 + x4 (the ushort x4, not
// c-note: x5, as in C) is sequenced in i32, whose SafeC arithmetic
// c-note: wraps like the C compiled result. Pointer dereferences are
// c-note: inside unsafe; the -5/-10 assignments to c_ushort wrap.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p1: ptr c_ushort, p2: ptr c_ushort) -> void {
    var x1: c_ushort = 0 as c_ushort;
    var x4: c_ushort = 0 as c_ushort;
    unsafe {
        x1 = *p1;
        x4 = *p2;
    }
    var x2: i32 = x1 as i32;
    var x3: i32 = x2 * 65536;
    var x6: i32 = x3 + (x4 as i32);
    var x7: c_uint = x6 as c_uint;
    if (x7 <= ((268435455 as i32) as c_uint)) {
        abort();
    }
    exit(0);
}
fn main() -> i32 {
    var x: c_ushort = (-5 as i32) as c_ushort;
    var y: c_ushort = (-10 as i32) as c_ushort;
    foo((&x) as ptr c_ushort, (&y) as ptr c_ushort);
    return 0;
}
