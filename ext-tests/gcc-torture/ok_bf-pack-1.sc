// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bf-pack-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bit-fields become plain fields, every store masked to the C field
// c-note: width (16/32 bits); the packed attribute is dropped because the
// c-note: test never observes layout or sizeof, only the field values.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct foo_s { half: c_uint, whole: c_ulong }
fn f(q: ptr foo_s) -> void {
    unsafe {
        if ((*q).half != (0x1234 as c_uint)) {
            abort();
        }
        if ((*q).whole != (0x56789abc as c_ulong)) {
            abort();
        }
    }
}
fn main() -> i32 {
    var bar: foo_s = foo_s { half: 0 as c_uint, whole: 0 as c_ulong };
    var m32u: u64 = 4294967295;
    bar.half = (0x1234 as c_uint) & (65535 as c_uint);
    bar.whole = (0x56789abc as c_ulong) & (m32u as c_ulong);
    f((&bar) as ptr foo_s);
    exit(0);
    return 0;
}
