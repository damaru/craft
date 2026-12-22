// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/strcmp-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: sizeof(long long) resolves to 8 (MAX_OFFSET/MAX_EXTRA 8,
// c-note: MAX_TEST 64), so MAX_LENGTH is 82; the long double union
// c-note: member maps to f64. Pointer walks become index loops into
// c-note: the union buf (as in memset-1); mod1/mod2 become absolute
// c-note: indices. Octal escapes become 0xa9/0xaa (\251/\252). The
// c-note: test() pointer arguments are built inside unsafe.
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
union Um { buf: [82]c_uchar, align_int: c_longlong, align_fp: f64 }
var u1: Um = Um { buf: [0, ..] };
var u2: Um = Um { buf: [0, ..] };
fn tst(s1: ptr c_uchar, s2: ptr c_uchar, expected: i32) -> void {
    var value: c_int = 0;
    unsafe {
        value = cs.strcmp(s1 as ptr const c_char, s2 as ptr const c_char);
    }
    if (expected < 0 && value >= (0 as c_int)) {
        abort();
    } else if (expected == 0 && value != (0 as c_int)) {
        abort();
    } else if (expected > 0 && value <= (0 as c_int)) {
        abort();
    }
}
fn main() -> i32 {
    for (var off1: i32 = 0; off1 < 8; off1 += 1) {
        for (var off2: i32 = 0; off2 < 8; off2 += 1) {
            for (var len: i32 = 0; len < 64; len += 1) {
                unsafe {
                    for (var i: i32 = 0; i < off1; i += 1) {
                        u1.buf[i] = 0 as c_uchar;
                    }
                    for (var i2: i32 = 0; i2 < len; i2 += 1) {
                        u1.buf[off1 + i2] = 'a' as c_uchar;
                    }
                    for (var i3: i32 = 0; i3 < 10; i3 += 1) {
                        u1.buf[off1 + len + i3] = 'x' as c_uchar;
                    }
                    for (var j: i32 = 0; j < off2; j += 1) {
                        u2.buf[j] = 0 as c_uchar;
                    }
                    for (var j2: i32 = 0; j2 < len; j2 += 1) {
                        u2.buf[off2 + j2] = 'a' as c_uchar;
                    }
                    for (var j3: i32 = 0; j3 < 10; j3 += 1) {
                        u2.buf[off2 + len + j3] = 'x' as c_uchar;
                    }
                }
                var m1: i32 = off1 + len;
                var m2: i32 = off2 + len;
                // case 1: both terminated
                unsafe {
                    u1.buf[m1] = 0 as c_uchar;
                    u2.buf[m2] = 0 as c_uchar;
                }
                var p1: ptr c_uchar = null;
                var p2: ptr c_uchar = null;
                unsafe {
                    p1 = (&u1.buf[off1]) as ptr c_uchar;
                    p2 = (&u2.buf[off2]) as ptr c_uchar;
                }
                tst(p1, p2, 0);
                // case 2
                unsafe {
                    u1.buf[m1] = 'a' as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 0 as c_uchar;
                }
                tst(p1, p2, 1);
                // case 3
                unsafe {
                    u1.buf[m1] = 0 as c_uchar;
                    u2.buf[m2] = 'a' as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 0 - 1);
                // case 4
                unsafe {
                    u1.buf[m1] = 'b' as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 'c' as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 0 - 1);
                // case 5
                unsafe {
                    u1.buf[m1] = 'c' as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 'b' as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 1);
                // case 6
                unsafe {
                    u1.buf[m1] = 'b' as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 0xa9 as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 0 - 1);
                // case 7
                unsafe {
                    u1.buf[m1] = 0xa9 as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 'b' as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 1);
                // case 8
                unsafe {
                    u1.buf[m1] = 0xa9 as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 0xaa as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 0 - 1);
                // case 9
                unsafe {
                    u1.buf[m1] = 0xaa as c_uchar;
                    u1.buf[m1 + 1] = 0 as c_uchar;
                    u2.buf[m2] = 0xa9 as c_uchar;
                    u2.buf[m2 + 1] = 0 as c_uchar;
                }
                tst(p1, p2, 1);
            }
        }
    }
    exit(0 as c_int);
    return 0;
}
