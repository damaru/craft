// source: refs/chibicc/test/arith.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. GNU statement expressions
// c-note: are SafeC block expressions, with pre/post inc-dec sequenced
// c-note: through temps. C int conditions become != 0 bool tests, ternaries
// c-note: become if expressions, and the GNU ?: operator becomes an if
// c-note: expression. Logical-not yields int in C; sizeof of it is modelled
// c-note: as sizeof(i32). Pointer differences are usize differences inside
// c-note: unsafe, and 0xffff... pointer casts are composed from usize values
// c-note: inside unsafe. (long double) casts become f64 casts. The discarded
// c-note: (void)-1 ternary statement is dropped (no observable effect).
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
fn main() -> i32 {
    chk(0, 0);
    chk(42, 42);
    chk(21, 5 + 20 - 4);
    chk(41, 12 + 34 - 5);
    chk(47, 5 + 6 * 7);
    chk(15, 5 * (9 - 6));
    chk(4, (3 + 5) / 2);
    chk(10, 0 - 10 + 20);
    chk(10, 0 - -10);
    chk(10, 0 - -10);
    chk(0, (0 == 1) as i32);
    chk(1, (42 == 42) as i32);
    chk(1, (0 != 1) as i32);
    chk(0, (42 != 42) as i32);
    chk(1, (0 < 1) as i32);
    chk(0, (1 < 1) as i32);
    chk(0, (2 < 1) as i32);
    chk(1, (0 <= 1) as i32);
    chk(1, (1 <= 1) as i32);
    chk(0, (2 <= 1) as i32);
    chk(1, (1 > 0) as i32);
    chk(0, (1 > 1) as i32);
    chk(0, (1 > 2) as i32);
    chk(1, (1 >= 0) as i32);
    chk(1, (1 >= 1) as i32);
    chk(0, (1 >= 2) as i32);
    chk(0, 1073741824 * 100 / 100);
    chk(7, { var i: i32 = 2; i += 5; i });
    chk(7, { var i: i32 = 2; i += 5; i });
    chk(3, { var i: i32 = 5; i -= 2; i });
    chk(3, { var i: i32 = 5; i -= 2; i });
    chk(6, { var i: i32 = 3; i *= 2; i });
    chk(6, { var i: i32 = 3; i *= 2; i });
    chk(3, { var i: i32 = 6; i /= 2; i });
    chk(3, { var i: i32 = 6; i /= 2; i });
    chk(3, { var i: i32 = 2; i += 1; i });
    chk(2, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = *p + 1; t = *p; }
        t
    });
    chk(0, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = *p - 1; t = *p; }
        t
    });
    chk(2, { var i: i32 = 2; var t: i32 = i; i += 1; t });
    chk(2, { var i: i32 = 2; var t: i32 = i; i -= 1; t });
    chk(3, { var i: i32 = 2; i += 1; i });
    chk(1, { var i: i32 = 2; i -= 1; i });
    chk(1, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { t = *p; p = p + 1; }
        t
    });
    chk(1, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { t = *p; p = p - 1; }
        t
    });
    chk(0, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        unsafe { *p = *p - 1; p = p + 1; }
        a[0]
    });
    chk(0, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        unsafe { *p = *p - 1; p = p - 1; }
        a[1]
    });
    chk(2, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { t = *p; *p = *p - 1; }
        a[2]
    });
    chk(2, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { t = *p; *p = *p - 1; p = p + 1; t = *p; }
        t
    });
    chk(0, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        unsafe { *p = *p - 1; p = p + 1; }
        a[0]
    });
    chk(0, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        unsafe { *p = *p - 1; p = p + 1; }
        a[1]
    });
    chk(2, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        unsafe { *p = *p - 1; p = p + 1; }
        a[2]
    });
    chk(2, {
        var a: [3]i32 = [0, 1, 2];
        var p: ptr i32 = (&a[1]) as ptr i32;
        var t: i32 = 0;
        unsafe { *p = *p - 1; p = p + 1; t = *p; }
        t
    });
    chk(0, (!(1 != 0)) as i32);
    chk(0, (!(2 != 0)) as i32);
    chk(1, (!(0 != 0)) as i32);
    chk(1, (!((0 as c_char) != (0 as c_char))) as i32);
    chk(0, (!((3 as c_long) != (0 as c_long))) as i32);
    chk(4, sizeof(i32) as i32);
    chk(4, sizeof(i32) as i32);
    chk(-1, (~0) as i32);
    chk(0, (~(0 - 1)) as i32);
    chk(5, 17 % 6);
    chk(5, ((17 as c_long) % (6 as c_long)) as i32);
    chk(2, { var i: i32 = 10; i %= 4; i });
    chk(2, { var i: c_long = 10 as c_long; i %= (4 as c_long); i as i32 });
    chk(0, 0 & 1);
    chk(1, 3 & 1);
    chk(3, 7 & 3);
    chk(10, { (0 - 1) & 10 });
    chk(1, ((0) | (1)));
    chk(19, ((0b10000) | (0b00011)));
    chk(0, ((0) ^ (0)));
    chk(0, ((0b1111) ^ (0b1111)));
    chk(52, ((0b111000) ^ (0b001100)));
    chk(2, { var i: i32 = 6; i &= 3; i });
    chk(7, { var i: i32 = 6; i |= 3; i });
    chk(10, { var i: i32 = 15; i ^= 5; i });
    chk(1, 1 << 0);
    chk(8, 1 << 3);
    chk(10, 5 << 1);
    chk(2, 5 >> 1);
    chk(-1, (0 - 1) >> 1);
    chk(1, { var i: i32 = 1; i <<= 0; i });
    chk(8, { var i: i32 = 1; i <<= 3; i });
    chk(10, { var i: i32 = 5; i <<= 1; i });
    chk(2, { var i: i32 = 5; i >>= 1; i });
    chk(-1, 0 - 1);
    chk(-1, { var i: i32 = 0 - 1; i });
    chk(-1, { var i: i32 = 0 - 1; i >>= 1; i });
    chk(2, if (0 != 0) { 1 } else { 2 });
    chk(1, if (1 != 0) { 1 } else { 2 });
    chk(-1, if (0 != 0) { 0 - 2 } else { 0 - 1 });
    chk(-2, if (1 != 0) { 0 - 2 } else { 0 - 1 });
    chk(4, sizeof(i32) as i32);
    chk(8, sizeof(c_long) as i32);
    chk(-1, (if (0 != 0) { (0 - 2) as c_long } else { (0 - 1) as c_long }) as i32);
    chk(-1, (if (0 != 0) { (0 - 2) as c_long } else { (0 - 1) as c_long }) as i32);
    chk(-2, (if (1 != 0) { (0 - 2) as c_long } else { (0 - 1) as c_long }) as i32);
    chk(-2, (if (1 != 0) { (0 - 2) as c_long } else { (0 - 1) as c_long }) as i32);
    chk(20, {
        var x: i32 = 0;
        var p: ptr i32 = (&x) as ptr i32;
        var d: i32 = 0;
        unsafe { d = (((p + 20) as usize) - (p as usize)) as i32; }
        d / (4 as i32)
    });
    chk(1, {
        var x: i32 = 0;
        var p: ptr i32 = (&x) as ptr i32;
        var d: bool = false;
        unsafe { d = ((p + 20) as usize) > (p as usize); }
        d as i32
    });
    chk(-20, {
        var x: i32 = 0;
        var p: ptr i32 = (&x) as ptr i32;
        var d: i32 = 0;
        unsafe { d = (((p - 20) as usize) - (p as usize)) as i32; }
        d / (4 as i32)
    });
    chk(1, {
        var x: i32 = 0;
        var p: ptr i32 = (&x) as ptr i32;
        var d: bool = false;
        unsafe { d = ((p - 20) as usize) < (p as usize); }
        d as i32
    });
    chk(15, {
        var a: ptr c_char = null;
        var b: ptr c_char = null;
        var d: i32 = 0;
        unsafe {
            a = ((0 as usize) - 1) as ptr c_char;
            b = (((0 as usize) - 1) - (15 as usize)) as ptr c_char;
            d = ((a as usize) - (b as usize)) as i32;
        }
        d
    });
    chk(-15, {
        var a: ptr c_char = null;
        var b: ptr c_char = null;
        var d: i32 = 0;
        unsafe {
            a = ((0 as usize) - 1) as ptr c_char;
            b = (((0 as usize) - 1) - (15 as usize)) as ptr c_char;
            d = ((b as usize) - (a as usize)) as i32;
        }
        d
    });
    chk(1, {
        var a: ptr void = null;
        var d: bool = false;
        unsafe {
            a = ((0 as usize) - 1) as ptr void;
            d = (a as usize) > (0 as usize);
        }
        d as i32
    });
    chk(3, if (3 != 0) { 3 } else { 5 });
    chk(5, if (0 != 0) { 3 } else { 5 });
    chk(4, {
        var i: i32 = 3;
        i += 1;
        var t: i32 = 10;
        if (i != 0) { t = i; }
        t
    });
    chk(3, (3 as f64) as i32);
    chk(5, ((3 as f64) + (2 as f64)) as i32);
    chk(6, ((3 as f64) * (2 as f64)) as i32);
    chk(5, ((3 as f64) + 2.0) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}