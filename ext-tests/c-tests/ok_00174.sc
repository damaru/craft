// source: refs/c-testsuite/tests/single-exec/00174.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// run: 69.120003
// run: 69.120000
// run: -44.440000
// run: 700.665200
// run: 0.217330
// run: 1 1 0 0 0 1
// run: 0 1 1 1 0 0
// run: 0 0 0 1 1 1
// run: 69.120003
// run: -44.439999
// run: 700.665222
// run: 0.217330
// run: 12.340000
// run: -12.340000
// run: 2.000000
// run: 0.909297
// c-note: a is f32, so the float arithmetic keeps the C float rounding and
// each float is promoted to f64 for the variadic printf; the double
// expressions stay f64; the comparisons are cast with as i32; sin comes
// from math.h; the unary + of +12.34 is dropped because SafeC has no
// unary plus and it is the identity on the literal
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
    fn sin(x: f64) -> f64;
}
fn main() -> i32 { unsafe {
    var a: f32 = 12.34 + 56.78;
    var two: i32 = 2;
    var r1: c_int = printf("%f\n", a as f64);
    var r2: c_int = printf("%f\n", 12.34 + 56.78);
    var r3: c_int = printf("%f\n", 12.34 - 56.78);
    var r4: c_int = printf("%f\n", 12.34 * 56.78);
    var r5: c_int = printf("%f\n", 12.34 / 56.78);
    var r6: c_int = printf("%d %d %d %d %d %d\n", (12.34 < 56.78) as i32, (12.34 <= 56.78) as i32, (12.34 == 56.78) as i32, (12.34 >= 56.78) as i32, (12.34 > 56.78) as i32, (12.34 != 56.78) as i32);
    var r7: c_int = printf("%d %d %d %d %d %d\n", (12.34 < 12.34) as i32, (12.34 <= 12.34) as i32, (12.34 == 12.34) as i32, (12.34 >= 12.34) as i32, (12.34 > 12.34) as i32, (12.34 != 12.34) as i32);
    var r8: c_int = printf("%d %d %d %d %d %d\n", (56.78 < 12.34) as i32, (56.78 <= 12.34) as i32, (56.78 == 12.34) as i32, (56.78 >= 12.34) as i32, (56.78 > 12.34) as i32, (56.78 != 12.34) as i32);
    a = 12.34;
    a += 56.78;
    var r9: c_int = printf("%f\n", a as f64);
    a = 12.34;
    a -= 56.78;
    var r10: c_int = printf("%f\n", a as f64);
    a = 12.34;
    a *= 56.78;
    var r11: c_int = printf("%f\n", a as f64);
    a = 12.34;
    a /= 56.78;
    var r12: c_int = printf("%f\n", a as f64);
    var r13: c_int = printf("%f\n", 12.34);
    var r14: c_int = printf("%f\n", -12.34);
    a = two as f32;
    var r15: c_int = printf("%f\n", a as f64);
    var r16: c_int = printf("%f\n", sin(two as f64));
    return 0;
} }