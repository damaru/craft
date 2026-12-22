// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040307-1.c
// tags: portable c89 needs-libc
// c-note: the eight 1-bit bit-fields become plain c_uint fields in a
// c-note: named struct (anonymous in C), each assignment masked with & 1;
// c-note: sdata.bit0-- used as a value is sequenced (save old, decrement
// c-note: masked, test old).
struct sdata_t { bit0: c_uint, bit1: c_uint, bit2: c_uint, bit3: c_uint, bit4: c_uint, bit5: c_uint, bit6: c_uint, bit7: c_uint }
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var b: i32 = 0;
    var sd: sdata_t = sdata_t { bit0: 1 as c_uint, bit1: 0 as c_uint, bit2: 0 as c_uint, bit3: 0 as c_uint, bit4: 0 as c_uint, bit5: 0 as c_uint, bit6: 0 as c_uint, bit7: 0 as c_uint };
    while (true) {
        var ov: c_uint = sd.bit0;
        sd.bit0 = (ov - (1 as c_uint)) & (1 as c_uint);
        if (ov == (0 as c_uint)) {
            break;
        }
        b += 1;
        if (b > 100) {
            break;
        }
    }
    if (b != 1) {
        abort();
    }
    return 0;
}
