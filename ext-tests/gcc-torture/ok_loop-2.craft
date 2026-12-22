// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/loop-2.c
// tags: portable c89 needs-libc
// c-note: K&R f(b) is normalised to a typed fn (b: i32, cast to
// c_uint for the unsigned loop comparison) and gains a return 0 the C
// c-note: code omits; the global array writes/reads are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: [2]i32 = [0, ..];
fn f(b: i32) -> i32 {
    for (var i: c_uint = 0 as c_uint; i < (b as c_uint); i += 1) {
        unsafe {
            a[i] = (i as i32) - 2;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        a[0] = 0;
        a[1] = 0;
    }
    f(2);
    var v0: i32 = 0;
    var v1: i32 = 0;
    unsafe {
        v0 = a[0];
        v1 = a[1];
    }
    if (v0 != -2 || v1 != -1) {
        abort();
    }
    exit(0);
    return 0;
}
