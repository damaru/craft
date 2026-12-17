// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/pr50310.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the empty asm volatile memory barriers are dropped.
// c-note: __builtin_isgreater/isgreaterequal/isless/islessequal are
// c-note: rewritten as the plain comparisons, __builtin_islessgreater
// c-note: as (x < y) || (x > y) and __builtin_isunordered as
// c-note: (x != x) || (y != y).
// c-note: __builtin_nan("") becomes the canonical quiet NaN bit pattern
// c-note: read through a union (same form as ok_copysign1.sc).
// c-note: globals s1/s2/s3 are renamed gs1/gs2/gs3; accesses are unsafe.
// c-note: the sixteen per-row loops (and their sixteen loop variables)
// c-note: are combined into one row loop with a per-row condition.
union DB { u: u64, d: f64 }
var gs1: [4]f64 = [0.0, ..];
var gs2: [4]f64 = [0.0, ..];
var gs3: [64]f64 = [0.0, ..];
extern "C" {
    fn abort() -> void;
}
fn nan_d() -> f64 {
    var b: DB = DB { u: (32760 as u64) << (48 as u64), d: 0.0 };
    unsafe {
        return b.d;
    }
}
fn foo() -> void {
    unsafe {
        for (var r: i32 = 0; r < 16; r += 1) {
            for (var j: i32 = 0; j < 4; j += 1) {
                var a1: f64 = gs1[j as usize];
                var a2: f64 = gs2[j as usize];
                var res: bool = false;
                if (r == 0) {
                    res = a1 > a2;
                } else if (r == 1) {
                    res = !(a1 > a2);
                } else if (r == 2) {
                    res = a1 >= a2;
                } else if (r == 3) {
                    res = !(a1 >= a2);
                } else if (r == 4) {
                    res = a1 < a2;
                } else if (r == 5) {
                    res = !(a1 < a2);
                } else if (r == 6) {
                    res = a1 <= a2;
                } else if (r == 7) {
                    res = !(a1 <= a2);
                } else if (r == 8) {
                    res = (a1 < a2) || (a1 > a2);
                } else if (r == 9) {
                    res = !((a1 < a2) || (a1 > a2));
                } else if (r == 10) {
                    res = (a1 != a1) || (a2 != a2);
                } else if (r == 11) {
                    res = !((a1 != a1) || (a2 != a2));
                } else if (r == 12) {
                    res = a1 > a2;
                } else if (r == 13) {
                    res = a1 <= a2;
                } else if (r == 14) {
                    res = a1 < a2;
                } else {
                    res = a1 >= a2;
                }
                gs3[(r * 4 + j) as usize] = if res { -1.0 } else { 0.0 };
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        gs1[0] = 5.0;
        gs1[1] = 6.0;
        gs1[2] = 5.0;
        gs1[3] = nan_d();
        gs2[0] = 6.0;
        gs2[1] = 5.0;
        gs2[2] = 5.0;
        gs2[3] = 5.0;
    }
    foo();
    var masks: [8]i32 = [2, 2 | 4, 1, 1 | 4, 1 | 2, 8, 2, 1];
    for (var i: i32 = 0; i < 16 * 4; i += 1) {
        var cur: f64 = 0.0;
        unsafe {
            cur = gs3[i as usize];
        }
        if (i >= 12 * 4 && (i & 3) == 3) {
            if (cur != 0.0) {
                abort();
            }
        } else {
            var mval: i32 = masks[(i / 8) as usize];
            var bit: i32 = 1 << (i & 3);
            var sel: i32 = 0;
            if ((i & 4) != 0) {
                sel = ~mval;
            } else {
                sel = mval;
            }
            var expected: f64 = if (bit & sel) != 0 { -1.0 } else { 0.0 };
            if (cur != expected) {
                abort();
            }
        }
    }
    return 0;
}
