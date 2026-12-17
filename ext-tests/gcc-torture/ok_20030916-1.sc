// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20030916-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #if CHAR_BIT == 8 is true on this target, so only that branch is
// c-note: kept; the ptr index write is in unsafe and the expected-value
// c-note: comparison is sequenced into a local c_uint.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(x: ptr c_uint) -> void {
    var i: c_uchar = 16 as c_uchar;
    for (var j: i32 = 0; j < 16; j += 1) {
        i += 232 as c_uchar;
        unsafe {
            x[i as usize] = 0 as c_uint;
        }
        i -= 231 as c_uchar;
    }
}
fn main() -> i32 {
    var x: [256]c_uint = [1 as c_uint, ..];
    f((&x[0]) as ptr c_uint);
    for (var i: i32 = 0; i < 256; i += 1) {
        var expect: c_uint = 1 as c_uint;
        if (i >= 8 && i < 248) {
            expect = 0 as c_uint;
        }
        if (x[i] != expect) {
            abort();
        }
    }
    exit(0);
    return 0;
}
