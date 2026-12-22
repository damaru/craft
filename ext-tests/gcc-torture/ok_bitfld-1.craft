// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-1.c
// tags: portable c89 needs-libc
// c-note: 7-bit fields become plain fields (i in i32, u in c_uint, values fit);
// c-note: the promotions in each % expression are spelled with explicit
// c-note: casts: bit.u promotes to i32 uncast, and to c_uint under the cast.

extern "C" {
    fn abort() -> void;
}
struct x_s { i: i32, u: c_uint }
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    var bitv: x_s = x_s { i: 0, u: 0 as c_uint };
    var u: c_uint = 61 as c_uint;
    var i: i32 = -13;
    var unsigned_result: c_uint = ((0 as c_uint) - (13 as c_uint)) % (61 as c_uint);
    var signed_result: i32 = -13 % 61;
    bitv.u = (61 as c_uint) & (127 as c_uint);
    u = 61 as c_uint;
    bitv.i = -13;
    i = -13;
    if ((i as c_uint) % u != unsigned_result) {
        abort();
    }
    if ((i as c_uint) % u != unsigned_result) {
        abort();
    }
    if (i % (bitv.u as i32) != signed_result) {
        abort();
    }
    if (bitv.i % (bitv.u as i32) != signed_result) {
        abort();
    }
    if ((i as c_uint) % bitv.u != unsigned_result) {
        abort();
    }
    if ((bitv.i as c_uint) % bitv.u != unsigned_result) {
        abort();
    }
    return 0;
}
