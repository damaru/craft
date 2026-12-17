// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/compare-fp-4.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the TEST/ORD/UNEQ-style macros become helper fns:
// c-note: __builtin_isunordered(a, b) becomes a != a || b != b;
// c-note: __builtin_inf/__builtin_nan become canonical inf and quiet NaN
// c-note: bit patterns built through a union. The pinf/ninf/NaN globals
// c-note: become locals in main (NaN is named nanv) and TEST(c) becomes a
// c-note: bool comparison with ok != 0. The int helpers gain a return 0.
union FB { u: u32, f: f32 }
extern "C" {
    fn abort() -> void;
}
fn inf_f() -> f32 {
    var b: FB = FB { u: (127 as u32) * (16777216 as u32), f: 0.0 as f32 };
    unsafe {
        return b.f;
    }
}
fn nan_f() -> f32 {
    var b: FB = FB { u: (32704 as u32) * (65536 as u32), f: 0.0 as f32 };
    unsafe {
        return b.f;
    }
}
fn isunord(a: f32, b: f32) -> bool {
    return a != a || b != b;
}
fn ord_(a: f32, b: f32) -> bool {
    return a < b || a >= b;
}
fn unord_(a: f32, b: f32) -> bool {
    return !ord_(a, b);
}
fn ltgt_(a: f32, b: f32) -> bool {
    return a < b || a > b;
}
fn uneq_(a: f32, b: f32) -> bool {
    return !ltgt_(a, b);
}
fn unlt_(a: f32, b: f32) -> bool {
    return a < b || isunord(a, b);
}
fn unle_(a: f32, b: f32) -> bool {
    return a <= b || isunord(a, b);
}
fn ungt_(a: f32, b: f32) -> bool {
    return a > b || isunord(a, b);
}
fn unge_(a: f32, b: f32) -> bool {
    return a >= b || isunord(a, b);
}
fn iuneq(x: f32, y: f32, ok: i32) -> i32 {
    if (uneq_(x, y) != (ok != 0)) { abort(); }
    if ((!ltgt_(x, y)) != (ok != 0)) { abort(); }
    if ((unle_(x, y) && unge_(x, y)) != (ok != 0)) { abort(); }
    return 0;
}
fn ieq(x: f32, y: f32, ok: i32) -> i32 {
    if ((ord_(x, y) && uneq_(x, y)) != (ok != 0)) { abort(); }
    return 0;
}
fn iltgt(x: f32, y: f32, ok: i32) -> i32 {
    if ((!uneq_(x, y)) != (ok != 0)) { abort(); }
    if (ltgt_(x, y) != (ok != 0)) { abort(); }
    if ((ord_(x, y) && (unlt_(x, y) || ungt_(x, y))) != (ok != 0)) { abort(); }
    return 0;
}
fn ine(x: f32, y: f32, ok: i32) -> i32 {
    if ((unlt_(x, y) || ungt_(x, y)) != (ok != 0)) { abort(); }
    if (((x < y) || (x > y) || unord_(x, y)) != (ok != 0)) { abort(); }
    return 0;
}
fn iunlt(x: f32, y: f32, ok: i32) -> i32 {
    if (unlt_(x, y) != (ok != 0)) { abort(); }
    if ((unord_(x, y) || (x < y)) != (ok != 0)) { abort(); }
    return 0;
}
fn ilt(x: f32, y: f32, ok: i32) -> i32 {
    if ((ord_(x, y) && unlt_(x, y)) != (ok != 0)) { abort(); }
    if (((x <= y) && (x != y)) != (ok != 0)) { abort(); }
    if (((x <= y) && (y != x)) != (ok != 0)) { abort(); }
    if (((x != y) && (x <= y)) != (ok != 0)) { abort(); }
    if (((y != x) && (x <= y)) != (ok != 0)) { abort(); }
    return 0;
}
fn iunle(x: f32, y: f32, ok: i32) -> i32 {
    if (unle_(x, y) != (ok != 0)) { abort(); }
    if ((unord_(x, y) || (x <= y)) != (ok != 0)) { abort(); }
    return 0;
}
fn ile(x: f32, y: f32, ok: i32) -> i32 {
    if ((ord_(x, y) && unle_(x, y)) != (ok != 0)) { abort(); }
    if (((x < y) || (x == y)) != (ok != 0)) { abort(); }
    if (((y > x) || (x == y)) != (ok != 0)) { abort(); }
    if (((x == y) || (x < y)) != (ok != 0)) { abort(); }
    if (((y == x) || (x < y)) != (ok != 0)) { abort(); }
    return 0;
}
fn iungt(x: f32, y: f32, ok: i32) -> i32 {
    if (ungt_(x, y) != (ok != 0)) { abort(); }
    if ((unord_(x, y) || (x > y)) != (ok != 0)) { abort(); }
    return 0;
}
fn igt(x: f32, y: f32, ok: i32) -> i32 {
    if ((ord_(x, y) && ungt_(x, y)) != (ok != 0)) { abort(); }
    if (((x >= y) && (x != y)) != (ok != 0)) { abort(); }
    if (((x >= y) && (y != x)) != (ok != 0)) { abort(); }
    if (((x != y) && (x >= y)) != (ok != 0)) { abort(); }
    if (((y != x) && (x >= y)) != (ok != 0)) { abort(); }
    return 0;
}
fn iunge(x: f32, y: f32, ok: i32) -> i32 {
    if (unge_(x, y) != (ok != 0)) { abort(); }
    if ((unord_(x, y) || (x >= y)) != (ok != 0)) { abort(); }
    return 0;
}
fn ige(x: f32, y: f32, ok: i32) -> i32 {
    if ((ord_(x, y) && unge_(x, y)) != (ok != 0)) { abort(); }
    if (((x > y) || (x == y)) != (ok != 0)) { abort(); }
    if (((y < x) || (x == y)) != (ok != 0)) { abort(); }
    if (((x == y) || (x > y)) != (ok != 0)) { abort(); }
    if (((y == x) || (x > y)) != (ok != 0)) { abort(); }
    return 0;
}
fn main() -> i32 {
    var pinf: f32 = inf_f();
    var ninf: f32 = 0.0 as f32 - pinf;
    var nanv: f32 = nan_f();
    iuneq(ninf, pinf, 0);
    iuneq(nanv, nanv, 1);
    iuneq(pinf, ninf, 0);
    iuneq(1.0 as f32, 4.0 as f32, 0);
    iuneq(3.0 as f32, 3.0 as f32, 1);
    iuneq(5.0 as f32, 2.0 as f32, 0);
    ieq(1.0 as f32, 4.0 as f32, 0);
    ieq(3.0 as f32, 3.0 as f32, 1);
    ieq(5.0 as f32, 2.0 as f32, 0);
    iltgt(ninf, pinf, 1);
    iltgt(nanv, nanv, 0);
    iltgt(pinf, ninf, 1);
    iltgt(1.0 as f32, 4.0 as f32, 1);
    iltgt(3.0 as f32, 3.0 as f32, 0);
    iltgt(5.0 as f32, 2.0 as f32, 1);
    ine(1.0 as f32, 4.0 as f32, 1);
    ine(3.0 as f32, 3.0 as f32, 0);
    ine(5.0 as f32, 2.0 as f32, 1);
    iunlt(nanv, ninf, 1);
    iunlt(pinf, nanv, 1);
    iunlt(pinf, ninf, 0);
    iunlt(pinf, pinf, 0);
    iunlt(ninf, ninf, 0);
    iunlt(1.0 as f32, 4.0 as f32, 1);
    iunlt(3.0 as f32, 3.0 as f32, 0);
    iunlt(5.0 as f32, 2.0 as f32, 0);
    ilt(1.0 as f32, 4.0 as f32, 1);
    ilt(3.0 as f32, 3.0 as f32, 0);
    ilt(5.0 as f32, 2.0 as f32, 0);
    iunle(nanv, ninf, 1);
    iunle(pinf, nanv, 1);
    iunle(pinf, ninf, 0);
    iunle(pinf, pinf, 1);
    iunle(ninf, ninf, 1);
    iunle(1.0 as f32, 4.0 as f32, 1);
    iunle(3.0 as f32, 3.0 as f32, 1);
    iunle(5.0 as f32, 2.0 as f32, 0);
    ile(1.0 as f32, 4.0 as f32, 1);
    ile(3.0 as f32, 3.0 as f32, 1);
    ile(5.0 as f32, 2.0 as f32, 0);
    iungt(nanv, ninf, 1);
    iungt(pinf, nanv, 1);
    iungt(pinf, ninf, 1);
    iungt(pinf, pinf, 0);
    iungt(ninf, ninf, 0);
    iungt(1.0 as f32, 4.0 as f32, 0);
    iungt(3.0 as f32, 3.0 as f32, 0);
    iungt(5.0 as f32, 2.0 as f32, 1);
    igt(1.0 as f32, 4.0 as f32, 0);
    igt(3.0 as f32, 3.0 as f32, 0);
    igt(5.0 as f32, 2.0 as f32, 1);
    iunge(nanv, ninf, 1);
    iunge(pinf, nanv, 1);
    iunge(ninf, pinf, 0);
    iunge(pinf, pinf, 1);
    iunge(ninf, ninf, 1);
    iunge(1.0 as f32, 4.0 as f32, 0);
    iunge(3.0 as f32, 3.0 as f32, 1);
    iunge(5.0 as f32, 2.0 as f32, 1);
    ige(1.0 as f32, 4.0 as f32, 0);
    ige(3.0 as f32, 3.0 as f32, 1);
    ige(5.0 as f32, 2.0 as f32, 1);
    return 0;
}
