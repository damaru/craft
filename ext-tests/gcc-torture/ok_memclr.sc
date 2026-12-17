// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memclr.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: mode(QI/HI/SI/DI) typedefs and the union members giving dst its
// c-note: alignment are dropped: the checks are bytewise and identical for
// c-note: every alignment. The macro-generated per-align/offset/count
// c-note: functions are concretized to loops over offset 0..7 and count
// c-note: 1..64. __builtin_memset becomes cinclude memset, __builtin_abort
// c-note: becomes abort, and the asm("") memory barrier is dropped.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
var dst: [88]c_uchar = [170 as c_uchar, ..];
fn check_one(off: i32, count: i32) -> void {
    for (var i: i32 = 0; i < 88; i += 1) {
        unsafe {
            dst[i] = 170 as c_uchar;
        }
    }
    unsafe {
        cs.memset((&dst[8 + off]) as ptr void, 0, count as usize);
    }
    for (var j: i32 = 0; j < 88; j += 1) {
        var v: c_uchar = 0 as c_uchar;
        unsafe {
            v = dst[j];
        }
        if (j < 8 + off) {
            if (v != (170 as c_uchar)) {
                abort();
            }
        } else {
            if (j < 8 + off + count) {
                if (v != (0 as c_uchar)) {
                    abort();
                }
            } else {
                if (v != (170 as c_uchar)) {
                    abort();
                }
            }
        }
    }
}
fn main() -> i32 {
    for (var off: i32 = 0; off < 8; off += 1) {
        for (var cnt: i32 = 1; cnt <= 64; cnt += 1) {
            check_one(off, cnt);
        }
    }
    return 0;
}
