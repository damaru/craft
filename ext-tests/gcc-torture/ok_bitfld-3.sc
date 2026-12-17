// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/bitfld-3.c
// tags: portable c89 needs-libc
// c-note: bit-fields become plain c_ulonglong fields; every binary operation
// c-note: between two fields is masked to the wider operand width (33/40/41
// c-note: bits), reproducing the C reduction of bit-field arithmetic to the
// c-note: field type; ++/-- stores are masked the same way. Large constants
// c-note: are built in u64 locals (the c_ulonglong literal context rejects
// c-note: them). The C ++/-- expressions are sequenced explicitly.

extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct s_s { u33: c_ulonglong, u40: c_ulonglong, u41: c_ulonglong }
fn main() -> i32 {
    var m33u: u64 = 0x1FFFFFFFF;
    var m40u: u64 = 0xFFFFFFFFFF;
    var m41u: u64 = 0x1FFFFFFFFFF;
    var ev40: u64 = 0x10000000000;
    var ev32: u64 = 0x200000000;
    var evA: u64 = 0x100100000;
    var evB: u64 = 0xFF00100000;
    var evC: u64 = 0x1FF00100000;
    var m33: c_ulonglong = m33u as c_ulonglong;
    var m40: c_ulonglong = m40u as c_ulonglong;
    var m41: c_ulonglong = m41u as c_ulonglong;
    var bigu: u64 = 0x100000000;
    var maxu: u64 = 0x1FFFFFFFF;
    var big: c_ulonglong = bigu as c_ulonglong;
    var av: s_s = s_s { u33: 0x100000 as c_ulonglong, u40: 0x100000 as c_ulonglong, u41: 0x100000 as c_ulonglong };
    var bv: s_s = s_s { u33: big & m33, u40: big & m40, u41: big & m41 };
    var cv: s_s = s_s { u33: maxu as c_ulonglong, u40: 0 as c_ulonglong, u41: 0 as c_ulonglong };
    cv.u33 = cv.u33 & m33;
    if ((av.u33 * av.u33) & m33 != (0 as c_ulonglong) || (av.u33 * av.u40) & m40 != (0 as c_ulonglong) || (av.u40 * av.u33) & m40 != (0 as c_ulonglong) || (av.u40 * av.u40) & m40 != (0 as c_ulonglong)) {
        abort();
    }
    if ((av.u33 * av.u41) & m41 != (ev40 as c_ulonglong) || (av.u40 * av.u41) & m41 != (ev40 as c_ulonglong) || (av.u41 * av.u33) & m41 != (ev40 as c_ulonglong) || (av.u41 * av.u40) & m41 != (ev40 as c_ulonglong) || (av.u41 * av.u41) & m41 != (ev40 as c_ulonglong)) {
        abort();
    }
    if ((bv.u33 + bv.u33) & m33 != (0 as c_ulonglong)) {
        abort();
    }
    if ((bv.u33 + bv.u40) & m40 != (ev32 as c_ulonglong) || (bv.u33 + bv.u41) & m41 != (ev32 as c_ulonglong) || (bv.u40 + bv.u33) & m40 != (ev32 as c_ulonglong) || (bv.u40 + bv.u40) & m40 != (ev32 as c_ulonglong) || (bv.u40 + bv.u41) & m41 != (ev32 as c_ulonglong) || (bv.u41 + bv.u33) & m41 != (ev32 as c_ulonglong) || (bv.u41 + bv.u40) & m41 != (ev32 as c_ulonglong) || (bv.u41 + bv.u41) & m41 != (ev32 as c_ulonglong)) {
        abort();
    }
    if ((av.u33 - bv.u33) & m33 != (evA as c_ulonglong) || (av.u33 - bv.u40) & m40 != (evB as c_ulonglong) || (av.u33 - bv.u41) & m41 != (evC as c_ulonglong) || (av.u40 - bv.u33) & m40 != (evB as c_ulonglong) || (av.u40 - bv.u40) & m40 != (evB as c_ulonglong) || (av.u40 - bv.u41) & m41 != (evC as c_ulonglong) || (av.u41 - bv.u33) & m41 != (evC as c_ulonglong) || (av.u41 - bv.u40) & m41 != (evC as c_ulonglong) || (av.u41 - bv.u41) & m41 != (evC as c_ulonglong)) {
        abort();
    }
    cv.u33 = (cv.u33 + (1 as c_ulonglong)) & m33;
    if (cv.u33 != (0 as c_ulonglong)) {
        abort();
    }
    cv.u40 = (cv.u40 - (1 as c_ulonglong)) & m40;
    if (cv.u40 != (m40u as c_ulonglong)) {
        abort();
    }
    if (cv.u41 != (0 as c_ulonglong)) {
        abort();
    }
    cv.u41 = (cv.u41 - (1 as c_ulonglong)) & m41;
    exit(0);
    return 0;
}
