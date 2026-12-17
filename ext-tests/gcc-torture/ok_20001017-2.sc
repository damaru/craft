// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001017-2.c
// tags: portable c89 needs-libc
// c-note: b and c are unsigned long (c_ulong) but passed to long* params, as
// c-note: in C; the &b/&c casts to ptr c_long and the derefs in fn_4parms are
// c-note: inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn fn_4parms(a: c_uchar, b: ptr c_long, c: ptr c_long, d: ptr c_uint) -> void {
    unsafe {
        if (*b != 1 || *c != 2 || *d != 3) {
            abort();
        }
    }
}
fn main() -> i32 {
    var a: c_uchar = 0;
    var b: c_ulong = 1;
    var c: c_ulong = 2;
    var d: c_uint = 3;
    unsafe {
        fn_4parms(a, (&b) as ptr c_long, (&c) as ptr c_long, (&d) as ptr c_uint);
    }
    return 0;
}
