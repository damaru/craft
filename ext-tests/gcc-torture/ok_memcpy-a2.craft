// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memcpy-a2.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: memcpy-ax.h is inlined by hand with ax_t fixed to a2_t: the
// c-note: mode(QI/HI/SI/DI) typedefs become pragma(align(2)) on the
// c-note: wrapper struct around the byte array; the union members other
// c-note: than v are dropped. The macro-generated per-offset/count
// c-note: functions are concretized to loops over offset 0..7 and count
// c-note: 1..64. __builtin_memcpy becomes cinclude memcpy,
// c-note: __builtin_abort becomes abort, asm("") barrier dropped.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
}
pragma(align(2))
struct Ax { v: [88]c_uchar }
var src: Ax = Ax { v: [1 as c_uchar, 2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar, 7 as c_uchar, 8 as c_uchar, 9 as c_uchar, 10 as c_uchar, 11 as c_uchar, 12 as c_uchar, 13 as c_uchar, 14 as c_uchar, 15 as c_uchar, 16 as c_uchar, 17 as c_uchar, 18 as c_uchar, 19 as c_uchar, 20 as c_uchar, 21 as c_uchar, 22 as c_uchar, 23 as c_uchar, 24 as c_uchar, 25 as c_uchar, 26 as c_uchar, 27 as c_uchar, 28 as c_uchar, 29 as c_uchar, 30 as c_uchar, 31 as c_uchar, 32 as c_uchar, 33 as c_uchar, 34 as c_uchar, 35 as c_uchar, 36 as c_uchar, 37 as c_uchar, 38 as c_uchar, 39 as c_uchar, 40 as c_uchar, 41 as c_uchar, 42 as c_uchar, 43 as c_uchar, 44 as c_uchar, 45 as c_uchar, 46 as c_uchar, 47 as c_uchar, 48 as c_uchar, 49 as c_uchar, 50 as c_uchar, 51 as c_uchar, 52 as c_uchar, 53 as c_uchar, 54 as c_uchar, 55 as c_uchar, 56 as c_uchar, 57 as c_uchar, 58 as c_uchar, 59 as c_uchar, 60 as c_uchar, 61 as c_uchar, 62 as c_uchar, 112 as c_uchar, 64 as c_uchar, 65 as c_uchar, 66 as c_uchar, 67 as c_uchar, 68 as c_uchar, 69 as c_uchar, 70 as c_uchar, 71 as c_uchar, 72 as c_uchar, 73 as c_uchar, 74 as c_uchar, 75 as c_uchar, 76 as c_uchar, 77 as c_uchar, 78 as c_uchar, 79 as c_uchar, 80 as c_uchar, 81 as c_uchar, 82 as c_uchar, 83 as c_uchar, 84 as c_uchar, 85 as c_uchar, 86 as c_uchar, 87 as c_uchar, 88 as c_uchar] };
var dst: Ax = Ax { v: [170 as c_uchar, ..] };
fn check_one(off: i32, count: i32) -> void {
    unsafe {
        dst.v = [170 as c_uchar, ..];
        cs.memcpy((&dst.v[8 + off]) as ptr void, (&src.v[8 + off]) as ptr const void, count as usize);
    }
    for (var j: i32 = 0; j < 88; j += 1) {
        var dv: c_uchar = 0 as c_uchar;
        var sv: c_uchar = 0 as c_uchar;
        unsafe {
            dv = dst.v[j];
            sv = src.v[j];
        }
        if (j < 8 + off) {
            if (dv != (170 as c_uchar)) {
                abort();
            }
        } else {
            if (j < 8 + off + count) {
                if (dv != sv) {
                    abort();
                }
            } else {
                if (dv != (170 as c_uchar)) {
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
