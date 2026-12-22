// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31169.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: HOST_WIDE_INT/HOST_BITS_PER_WIDE_INT are folded to c_long/
// c-note: c_ulong and 64. The 9-bit precision field becomes a plain
// c-note: i32 (the test only stores 1). Reading it through the
// c-note: pointer parameter goes through a local copy in unsafe.
// c-note: Shifts use c_ulong amounts converted from the i32 width.
extern "C" {
    fn abort() -> void;
}
struct tree_type { precision: i32 }
fn sign_bit_p(t: ptr tree_type, val_hi: c_long, val_lo: c_ulong) -> i32 {
    var tp: ptr tree_type = t;
    var width: i32 = 0;
    var hi: c_ulong = 0;
    var lo: c_ulong = 0;
    var mask_hi: c_ulong = 0;
    var mask_lo: c_ulong = 0;
    unsafe {
        width = (*tp).precision;
    }
    if (width > 64) {
        hi = (1 as c_ulong) << (((width - 64 - 1) as i32) as c_ulong);
        lo = 0;
        mask_hi = (((0 as c_ulong) - (1 as c_ulong)) >> (((2 * 64 - width) as i32) as c_ulong));
        mask_lo = (0 as c_ulong) - (1 as c_ulong);
    } else {
        hi = 0;
        lo = (1 as c_ulong) << (((width - 1) as i32) as c_ulong);
        mask_hi = 0;
        mask_lo = (((0 as c_ulong) - (1 as c_ulong)) >> (((64 - width) as i32) as c_ulong));
    }
    if ((((val_hi) as c_ulong) & mask_hi) == hi && (val_lo & mask_lo) == lo) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var t: tree_type = tree_type { precision: 1 };
    if (sign_bit_p((&t) as ptr tree_type, 0, (0 as c_ulong) - (1 as c_ulong)) == 0) {
        abort();
    }
    return 0;
}
