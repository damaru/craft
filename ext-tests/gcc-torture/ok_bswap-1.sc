// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bswap-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_bswap64 in g is rewritten with plain shifts and masks;
// c-note: f keeps its union byte-reversal form (field access inside unsafe).
// c-note: The repeated f/g comparisons become one loop over the same
// c-note: values. The noinline attribute is dropped.

extern "C" {
    fn abort() -> void;
}
union U_b { a: c_ulonglong, b: [8]c_uchar }
fn g(av: c_ulonglong) -> c_ulonglong {
    var b0: c_ulonglong = av & (255 as c_ulonglong);
    var b1: c_ulonglong = (av >> 8) & (255 as c_ulonglong);
    var b2: c_ulonglong = (av >> 16) & (255 as c_ulonglong);
    var b3: c_ulonglong = (av >> 24) & (255 as c_ulonglong);
    var b4: c_ulonglong = (av >> 32) & (255 as c_ulonglong);
    var b5: c_ulonglong = (av >> 40) & (255 as c_ulonglong);
    var b6: c_ulonglong = (av >> 48) & (255 as c_ulonglong);
    var b7: c_ulonglong = (av >> 56) & (255 as c_ulonglong);
    return (b0 << 56) | (b1 << 48) | (b2 << 40) | (b3 << 32) | (b4 << 24) | (b5 << 16) | (b6 << 8) | b7;
}
fn f(av: c_ulonglong) -> c_ulonglong {
    var a: U_b = U_b { a: 0 as c_ulonglong };
    var b: U_b = U_b { a: 0 as c_ulonglong };
    unsafe {
        a.a = av;
        b.b[0] = a.b[7];
        b.b[1] = a.b[6];
        b.b[2] = a.b[5];
        b.b[3] = a.b[4];
        b.b[4] = a.b[3];
        b.b[5] = a.b[2];
        b.b[6] = a.b[1];
        b.b[7] = a.b[0];
        return b.a;
    }
}
fn main() -> i32 {
    if (sizeof(c_ulonglong) != sizeof(c_char) * (8 as usize)) {
        return 0;
    }
    var vals: [8]u64 = [0x12, 0x1234, 0x123456, 0x12345678, 0x1234567890, 0x123456789012, 0x12345678901234, 0x1234567890123456];
    for (var i: i32 = 0; i < 8; i += 1) {
        var v: u64 = vals[i as usize];
        if (f(v as c_ulonglong) != g(v as c_ulonglong)) {
            abort();
        }
    }
    return 0;
}
