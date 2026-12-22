// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr83362.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; the __UINT8_TYPE__/__UINT32_TYPE__
// c-note: typedefs are resolved directly to c_uchar/c_uint (aliases to
// c-note: prelude names are rejected); do-while becomes a structured
// c-note: while (true) with break; globals are in unsafe.
var a: c_uint = 0 as c_uint;
var b: c_uint = 0 as c_uint;
var c: c_uchar = 0 as c_uchar;
var d: c_uint = 0 as c_uint;
var e: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
}
fn foo(p: c_uint) -> c_uint {
    unsafe {
        while (true) {
            e = e / (4095 as c_uint);
            if (p > (c as c_uint)) {
                d = 0 as c_uint;
            }
            e = e - (3 as c_uint);
            e = e * (((b <= a) as i32) as c_uint);
            if (!((e as u32) >= (88030 as u32))) {
                break;
            }
        }
        return e;
    }
}
fn main() -> i32 {
    var x: c_uint = foo(1164 as c_uint);
    if (x != 253 as c_uint) {
        abort();
    }
    return 0;
}
