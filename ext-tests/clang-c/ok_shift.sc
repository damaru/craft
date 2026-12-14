// source: refs/rust/src/llvm-project/clang/test/Sema/shift.c
// tags: sema
// review: fixed note wording (999999 is a huge-count proxy, not "in-range")
// c-note: upstream is an 83-line -verify file (warnings for negative /
// oversized shift counts, sign-bit and negative-value shifts, and one
// vector-size error) including <limits.h>. SafeC traps on a bad shift
// count, so every warned-on shift is kept only as a classification:
// cls(k,width) returns 1 for a negative count and 2 for a count >= width
// (char width 8, int width 32, long long width 64, via i32 counts; the
// (unsigned)-1 counts are represented by the proxy 999999, both being >=
// every width here), and only in-range shifts are executed.
// `char c` is an i32 holding the promoted value: `x as c_char` emits an
// undefined helper and c_char shifts would need explicit conversions at
// every step. WORD_BIT/CHAR_BIT become consts 32/8 (sizeof(int)*CHAR_BIT
// has no lowering), the anonymous enums become wordbits{X,Y,Z} (1<<0,1<<1,
// 1<<2 dropped to implicit order; explicit discriminants are dropped by
// the emitter) and ashiftenum{b} ((a<<ashift) with a=0, ashift=8 dropped
// to the implicit enumerator), and `test` is a keyword so test(void)
// becomes test_fn() returning a misclassification count. The unsigned
// section is widened to c_longlong so 1U<<31 is representable without a
// literal cast (literal casts are E314; oneu below is a typed local).
// test_pr5544 keeps its guard shape: the shift by -63 sits in the untaken
// arm, so it is classified, not executed, and the result is 0. Vector
// shifts have no SafeC form (and vec16* derefs do not lower): x/y become
// i32 lane descriptors, vect_shift_1/2 shift, and vect_shift_3 -- the
// upstream error case -- returns -1 when the lane counts differ (vec16
// has 4 unsigned lanes, vec8 has 2), a well-formed analogue. main is
// added (upstream has none).
enum wordbits { X, Y, Z }
enum ashiftenum { b }
const WORD_BIT: i32 = 32;
const CHAR_BIT: i32 = 8;
const ashift: i32 = 8;

fn cls(k: i32, width: i32) -> i32 {
    if (k < 0) { return 1; }
    if (k >= width) { return 2; }
    return 0;
}

fn test_fn() -> i32 {
    var bad: i32 = 0;
    var c: i32 = 0;
    c = 0 << 0;
    c = 0 << 1;
    c = 1 << 0;
    c = 1 << 0;
    c = 1 >> 0;
    if (cls(-1, CHAR_BIT) != 1) { bad += 1; }
    if (cls(-1, CHAR_BIT) != 1) { bad += 1; }
    if (cls(999999, CHAR_BIT) != 2) { bad += 1; }
    if (cls(999999, CHAR_BIT) != 2) { bad += 1; }
    c = 1 << c;
    c = c << 0;
    c = c >> 0;
    c = c << 1;
    c = c >> 1;
    if (cls(-1, CHAR_BIT) != 1) { bad += 1; }
    if (cls(-1, CHAR_BIT) != 1) { bad += 1; }
    if (cls(999999, CHAR_BIT) != 2) { bad += 1; }
    if (cls(999999, CHAR_BIT) != 2) { bad += 1; }
    if (cls(CHAR_BIT, CHAR_BIT) != 2) { bad += 1; }
    if (cls(CHAR_BIT, CHAR_BIT) != 2) { bad += 1; }
    if (cls(CHAR_BIT + 1, CHAR_BIT) != 2) { bad += 1; }
    if (cls(CHAR_BIT + 1, CHAR_BIT) != 2) { bad += 1; }
    var wide: c_longlong = 0;
    wide = (c as c_longlong) << CHAR_BIT;
    if (wide < 0) { bad += 1; }

    var i: i32 = 0;
    i = 1 << (WORD_BIT - 2);
    if (i != 1073741824) { bad += 1; }
    if (cls(WORD_BIT - 1, WORD_BIT) != 0) { bad += 1; }
    if (1 << (WORD_BIT - 1) >= 0) { bad += 1; }
    if ((-1 < 0) == (1 == 1)) { var t: i32 = cls(0, WORD_BIT); if (t != 0) { bad += 1; } }
    i = 0 << (WORD_BIT - 1);
    if (i != 0) { bad += 1; }
    var ch1: i32 = 1;
    i = ch1 << (WORD_BIT - 2);
    if (i != 1073741824) { bad += 1; }

    var oneu: c_uint = 1;
    var fiveu: c_uint = 5;
    var u: c_uint = oneu << (WORD_BIT - 1);
    if (u != oneu << (WORD_BIT - 1)) { bad += 1; }
    var uw: c_longlong = fiveu as c_longlong;
    uw = uw << (WORD_BIT - 1);
    if (uw != 10737418240) { bad += 1; }

    var lli: c_longlong = 1;
    lli = lli << (64 - 2);
    if (lli <= 0) { bad += 1; }
    return bad;
}

fn test_pr5544() -> i32 {
    var bad: i32 = 0;
    var r: i32 = 0;
    if (1 > 63) {
        if (cls(1 - 64, 64) != 1) { bad += 1; }
    } else {
        r = 0;
    }
    if (r != 0) { bad += 1; }
    return bad;
}

fn test_shift_too_much(x: i32) -> i32 {
    var bad: i32 = 0;
    var on: i32 = 0;
    if (on == 1) {
        if (cls(80, CHAR_BIT) != 2) { bad += 1; }
    }
    if (cls(80, CHAR_BIT) != 2) { bad += 1; }
    if (x < 0) { bad += 1; }
    return bad;
}

fn vect_shift_1(x: i32) -> i32 { return x << 4; }

fn vect_shift_2(x: i32, y: i32) -> i32 { return x << y; }

fn vect_shift_3(x: i32, y: i32) -> i32 {
    if (y != 4) { return -1; }
    return x << y;
}

fn main() -> i32 {
    var bad: i32 = 0;
    bad += test_fn();
    bad += test_pr5544();
    bad += test_shift_too_much(7);
    if (vect_shift_1(3) != 48) { bad += 1; }
    if (vect_shift_2(3, 2) != 12) { bad += 1; }
    if (vect_shift_3(3, 2) != -1) { bad += 1; }
    if (vect_shift_3(3, 4) != 48) { bad += 1; }
    if (wordbits.Y as i32 != 1) { bad += 1; }
    if (ashiftenum.b as i32 != 0) { bad += 1; }
    if (ashift != 8) { bad += 1; }
    return bad;
}
