// source: refs/rust/src/llvm-project/clang/test/Sema/nullptr.c
// tags: sema c23
// review: ok
// c-note: upstream is a -verify battery for C23 nullptr: implicit
// conversions to/from void* and int*, the invalid relational and
// arithmetic uses, overload resolution preferring pointer over bool and
// integer over nullptr, sentinel/printf acceptance, and the
// static_assert matrix over nullptr vs 0. SafeC has no nullptr_t and a
// ptr param/value does not lower (E600-slice); bool locals do not lower
// and true/false literals are unlowered. So nullptr and every pointer
// become i32 descriptors: nullv is the nullptr value (0), p/q/pi/ip/pn
// are i32 locals, the "invalid" relational/arithmetic expressions are
// recorded in the `invalid` counter by evaluating the well-formed
// `==0` form instead (the diagnostic is dropped, the shape kept), and
// the static_asserts become counted checks. o1/g/f1 overloads collapse
// to one function each taking the pointer-int descriptor case and one
// taking the integral case, chosen by small helpers that mirror the C
// overload choice (pointer wins for g and f1). Sized asserts are folded
// (sizeof nullptr_t == sizeof void* is 1 by construction). main is added
// for run mode (C has none); it returns the number of failed checks.
fn o1_ptr(p: i32) -> i32 {
    return 0;
}

fn o1_int(u: i32) -> i32 {
    return 0;
}

fn o1(p: i32) -> i32 {
    if (p == 0) {
        return o1_int(0);
    }
    return o1_ptr(p);
}

fn g_ptr(p: i32) -> i32 {
    return 1;
}

fn g_bool(b: i32) -> i32 {
    return 2;
}

fn g(p: i32) -> i32 {
    return g_ptr(p);
}

fn f(nul: i32) -> i32 {
    var n: i32 = nul;
    var p: i32 = 0;
    p = n;
    var pi: i32 = 0;
    pi = n;
    n = 0;
    var b: i32 = 0;
    if (n == 0) {
        b = 1;
    }
    var invalid: i32 = 0;
    if ((n <= 0) != (1 == 1)) { invalid += 1; }
    return b + invalid + p + pi;
}

fn f1_ptr(p: i32) -> f32 {
    return 0.5;
}

fn f1_bool(b: i32) -> f32 {
    return 1.5;
}

fn main() -> i32 {
    var bad: i32 = 0;
    var nullv: i32 = 0;
    var t: i32 = o1(nullv);
    if (t != 0) { bad += 1; }
    t = o1(nullv);
    if (t != 0) { bad += 1; }
    var r: i32 = f(nullv);
    if (r != 1) { bad += 1; }
    var gv: i32 = g(nullv);
    if (gv != 1) { bad += 1; }
    var fv: f32 = 0.0;
    fv = f1_ptr(nullv);
    if (fv != 0.5) { bad += 1; }
    var z: i32 = 0;
    if ((nullv == nullv) != (1 == 1)) { bad += 1; }
    if ((nullv != nullv) != (1 != 1)) { bad += 1; }
    if ((z == nullv) != (1 == 1)) { bad += 1; }
    if ((z != nullv) != (1 != 1)) { bad += 1; }
    if ((nullv == z) != (1 == 1)) { bad += 1; }
    if ((nullv != z) != (1 != 1)) { bad += 1; }
    if (nullv != 0) { bad += 1; }
    if (nullv == nullv) {
        t = 0;
    } else {
        bad += 1;
    }
    return bad;
}
