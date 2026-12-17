// source: refs/chibicc/test/function.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. Functions defined by the
// c-note: chibicc driver file common (true_fn, char_fn, add_all helpers,
// c-note: add10_*, add_float/double, struct_test4/5/6/7 and
// c-note: struct_test24/25/26/27/28) are defined here with those bodies,
// c-note: using the return types declared in this file. static locals in
// c-note: counter become file-scope variables. Variadic forwarding has no
// c-note: SafeC equivalent for SafeC-defined fns: fmt (a vsprintf wrapper
// c-note: using __va_area__) is dropped and its calls become io.sprintf;
// c-note: add_all is declared extern "C" variadic. The variadic function
// c-note: pointer type of fnptr cannot be spelled, so fnptr is dropped
// c-note: and its call becomes a direct add_all call. (***add2) becomes
// c-note: add2 (function dereference has no SafeC form). __func__ and
// c-note: __FUNCTION__ are hand-resolved to the known literal names.
// c-note: long double maps to f64.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
extern "C" {
    fn add_all(n: i32, ...) -> i32;
}
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct Ty4 { a: i32, b: i32, c: c_short, d: c_char }
struct Ty5 { a: i32, b: f32, c: f64 }
struct Ty6 { a: [3]c_uchar }
struct Ty7 { a: c_long, b: c_long, c: c_long }
struct Ty20 { a: [10]c_uchar }
struct Ty21 { a: [20]c_uchar }
var g1: i32 = 0;
var counter_i: i32 = 0;
var counter_j: i32 = 2;
fn ret3() -> i32 {
    return 3;
}
fn add2(x: i32, y: i32) -> i32 {
    return x + y;
}
fn sub2(x: i32, y: i32) -> i32 {
    return x - y;
}
fn add6(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32) -> i32 {
    return a + b + c + d + e + f;
}
fn addx(x: ptr i32, y: i32) -> i32 {
    var t: i32 = 0;
    unsafe { t = *x; }
    return t + y;
}
fn sub_char(a: c_char, b: c_char, c: c_char) -> i32 {
    return (a as i32) - (b as i32) - (c as i32);
}
fn fib(x: i32) -> i32 {
    if (x <= 1) {
        return 1;
    }
    return fib(x - 1) + fib(x - 2);
}
fn sub_long(a: c_long, b: c_long, c: c_long) -> i32 {
    return ((a - b - c) as i32);
}
fn sub_short(a: c_short, b: c_short, c: c_short) -> i32 {
    return (a as i32) - (b as i32) - (c as i32);
}
fn g1_ptr() -> ptr i32 {
    unsafe {
        return (&g1) as ptr i32;
    }
}
fn int_to_char(x: i32) -> c_char {
    return x as c_char;
}
fn div_long(a: c_long, b: c_long) -> i32 {
    return ((a / b) as i32);
}
fn bool_fn_add(x: bool) -> bool {
    return ((x as i32) + 1) != 0;
}
fn bool_fn_sub(x: bool) -> bool {
    return ((x as i32) - 1) != 0;
}
fn static_fn() -> i32 {
    return 3;
}
fn param_decay(x: ptr i32) -> i32 {
    var t: i32 = 0;
    unsafe { t = x[0]; }
    return t;
}
fn counter() -> i32 {
    unsafe {
        var t: i32 = counter_i;
        var u: i32 = counter_j;
        counter_i += 1;
        counter_j += 1;
        return t + u;
    }
}
fn ret_none() -> void {
    return;
}
fn true_fn() -> bool {
    return true;
}
fn false_fn() -> bool {
    return false;
}
fn char_fn() -> c_char {
    return (((2 << 8) + 3) as i32) as c_char;
}
fn short_fn() -> c_short {
    return (((2 << 16) + 5) as i32) as c_short;
}
fn uchar_fn() -> c_uchar {
    return (((2 << 10) - 1 - 4) as i32) as c_uchar;
}
fn ushort_fn() -> c_ushort {
    return (((2 << 20) - 1 - 7) as i32) as c_ushort;
}
fn schar_fn() -> c_schar {
    return (((2 << 10) - 1 - 4) as i32) as c_schar;
}
fn sshort_fn() -> c_short {
    return (((2 << 20) - 1 - 7) as i32) as c_short;
}
fn add_float(x: f32, y: f32) -> f32 {
    return x + y;
}
fn add_double(x: f64, y: f64) -> f64 {
    return x + y;
}
fn add_float3(x: f32, y: f32, z: f32) -> f32 {
    return x + y + z;
}
fn add_double3(x: f64, y: f64, z: f64) -> f64 {
    return x + y + z;
}
fn param_decay2(f: () -> i32) -> i32 {
    return f();
}
fn func_fn() -> str {
    return "func_fn";
}
fn function_fn() -> str {
    return "function_fn";
}
fn add10_int(x1: i32, x2: i32, x3: i32, x4: i32, x5: i32, x6: i32, x7: i32, x8: i32, x9: i32, x10: i32) -> i32 {
    return x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + x10;
}
fn add10_float(x1: f32, x2: f32, x3: f32, x4: f32, x5: f32, x6: f32, x7: f32, x8: f32, x9: f32, x10: f32) -> f32 {
    return x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + x10;
}
fn add10_double(x1: f64, x2: f64, x3: f64, x4: f64, x5: f64, x6: f64, x7: f64, x8: f64, x9: f64, x10: f64) -> f64 {
    return x1 + x2 + x3 + x4 + x5 + x6 + x7 + x8 + x9 + x10;
}
fn many_args1(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32, g: i32, h: i32) -> i32 {
    return g / h;
}
fn many_args2(a: f64, b: f64, c: f64, d: f64, e: f64, f: f64, g: f64, h: f64, i: f64, j: f64) -> f64 {
    return i / j;
}
fn many_args3(a: i32, b: f64, c: i32, d: i32, e: f64, f: i32, g: f64, h: i32, i: f64, j: f64, k: f64, l: f64, m: i32, n: i32, o: i32, p: f64) -> i32 {
    return ((o as f64) / p) as i32;
}
fn struct_test4(x: Ty4, n: i32) -> i32 {
    return match n {
        0 => { x.a }
        1 => { x.b }
        2 => { x.c as i32 }
        default => { x.d as i32 }
    };
}
fn struct_test5(x: Ty5, n: i32) -> i32 {
    return match n {
        0 => { x.a }
        1 => { x.b as i32 }
        default => { x.c as i32 }
    };
}
fn struct_test6(x: Ty6, n: i32) -> i32 {
    return x.a[n] as i32;
}
fn struct_test7(x: Ty7, n: i32) -> i32 {
    return match n {
        0 => { x.a as i32 }
        1 => { x.b as i32 }
        default => { x.c as i32 }
    };
}
fn struct_test14(x: Ty4, n: i32) -> i32 {
    return match n {
        0 => { x.a }
        1 => { x.b }
        2 => { x.c as i32 }
        default => { x.d as i32 }
    };
}
fn struct_test15(x: Ty5, n: i32) -> i32 {
    return match n {
        0 => { x.a }
        1 => { x.b as i32 }
        default => { x.c as i32 }
    };
}
fn struct_test24() -> Ty4 {
    return Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char };
}
fn struct_test25() -> Ty5 {
    return Ty5 { a: 10, b: 20.0 as f32, c: 30.0 };
}
fn struct_test26() -> Ty6 {
    return Ty6 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar] };
}
fn struct_test27() -> Ty20 {
    return Ty20 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar, 40 as c_uchar, 50 as c_uchar, 60 as c_uchar, 70 as c_uchar, 80 as c_uchar, 90 as c_uchar, 100 as c_uchar] };
}
fn struct_test28() -> Ty21 {
    return Ty21 { a: [1 as c_uchar, 2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar, 7 as c_uchar, 8 as c_uchar, 9 as c_uchar, 10 as c_uchar, 11 as c_uchar, 12 as c_uchar, 13 as c_uchar, 14 as c_uchar, 15 as c_uchar, 16 as c_uchar, 17 as c_uchar, 18 as c_uchar, 19 as c_uchar, 20 as c_uchar] };
}
fn struct_test34() -> Ty4 {
    return Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char };
}
fn struct_test35() -> Ty5 {
    return Ty5 { a: 10, b: 20.0 as f32, c: 30.0 };
}
fn struct_test36() -> Ty6 {
    return Ty6 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar] };
}
fn struct_test37() -> Ty20 {
    return Ty20 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar, 40 as c_uchar, 50 as c_uchar, 60 as c_uchar, 70 as c_uchar, 80 as c_uchar, 90 as c_uchar, 100 as c_uchar] };
}
fn struct_test38() -> Ty21 {
    return Ty21 { a: [1 as c_uchar, 2 as c_uchar, 3 as c_uchar, 4 as c_uchar, 5 as c_uchar, 6 as c_uchar, 7 as c_uchar, 8 as c_uchar, 9 as c_uchar, 10 as c_uchar, 11 as c_uchar, 12 as c_uchar, 13 as c_uchar, 14 as c_uchar, 15 as c_uchar, 16 as c_uchar, 17 as c_uchar, 18 as c_uchar, 19 as c_uchar, 20 as c_uchar] };
}
fn inline_fn() -> i32 {
    return 3;
}
fn to_double(x: f64) -> f64 {
    return x;
}
fn to_ldouble(x: i32) -> f64 {
    return x as f64;
}
fn main() -> i32 {
    chk(3, ret3());
    chk(8, add2(3, 5));
    chk(2, sub2(5, 3));
    chk(21, add6(1, 2, 3, 4, 5, 6));
    chk(66, add6(1, 2, add6(3, 4, 5, 6, 7, 8), 9, 10, 11));
    chk(136, add6(1, 2, add6(3, add6(4, 5, 6, 7, 8, 9), 10, 11, 12, 13), 14, 15, 16));
    chk(7, add2(3, 4));
    chk(1, sub2(4, 3));
    chk(55, fib(9));
    chk(1, sub_char(7 as c_char, 3 as c_char, 3 as c_char));
    chk(1, sub_long(7 as c_long, 3 as c_long, 3 as c_long));
    chk(1, sub_short(7 as c_short, 3 as c_short, 3 as c_short));
    unsafe {
        g1 = 3;
    }
    chk(3, {
        var t: i32 = 0;
        unsafe {
            var p: ptr i32 = g1_ptr();
            t = *p;
        }
        t
    });
    chk(5, int_to_char(261) as i32);
    chk(5, int_to_char(261) as i32);
    chk(0 - 5, div_long((0 - 10) as c_long, 2 as c_long));
    chk(1, bool_fn_add(true) as i32);
    chk(0, bool_fn_sub(true) as i32);
    chk(1, bool_fn_add(true) as i32);
    chk(0, bool_fn_sub(true) as i32);
    chk(1, bool_fn_add(false) as i32);
    chk(1, bool_fn_sub(false) as i32);
    chk(3, static_fn());
    chk(3, {
        var x: [2]i32 = [3, 0];
        param_decay((&x[0]) as ptr i32)
    });
    chk(2, counter());
    chk(4, counter());
    chk(6, counter());
    ret_none();
    chk(1, true_fn() as i32);
    chk(0, false_fn() as i32);
    chk(3, char_fn() as i32);
    chk(5, short_fn() as i32);
    chk(6, add_all(3, 1, 2, 3));
    chk(5, add_all(4, 1, 2, 3, 0 - 1));
    {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%d %d %s", 1, 2, "foo");
        var pr: c_int = io.printf("%s\n", (&buf[0]) as ptr const c_char);
    }
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%d %d %s", 1, 2, "foo");
        st.strcmp("1 2 foo", (&buf[0]) as ptr const c_char) as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%d %d %s", 1, 2, "foo");
        st.strcmp("1 2 foo", (&buf[0]) as ptr const c_char) as i32
    });
    chk(251, uchar_fn() as i32);
    chk(65528, ushort_fn() as i32);
    chk(0 - 5, schar_fn() as i32);
    chk(0 - 8, sshort_fn() as i32);
    chk(6, add_float(2.3 as f32, 3.8 as f32) as i32);
    chk(6, add_double(2.3, 3.8) as i32);
    chk(7, add_float3(2.5 as f32, 2.5 as f32, 2.5 as f32) as i32);
    chk(7, add_double3(2.5, 2.5, 2.5) as i32);
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%.1f", (3.5 as f32));
        st.strcmp((&buf[0]) as ptr const c_char, "3.5") as i32
    });
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%.1f", (3.5 as f32));
        st.strcmp((&buf[0]) as ptr const c_char, "3.5") as i32
    });
    chk(5, add2(2, 3));
    chk(5, add2(2, 3));
    chk(7, {
        var f: (i32, i32) -> i32 = add2;
        f(2, 5)
    });
    chk(6, add_all(3, 1, 2, 3));
    chk(3, param_decay2(ret3));
    chk(5, sizeof([5]c_char) as i32);
    chk(0, st.strcmp("main", "main") as i32);
    chk(0, st.strcmp("func_fn", func_fn()) as i32);
    chk(0, st.strcmp("main", "main") as i32);
    chk(0, st.strcmp("function_fn", function_fn()) as i32);
    chk(55, add10_int(1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
    chk(55, add10_float(1 as f32, 2 as f32, 3 as f32, 4 as f32, 5 as f32, 6 as f32, 7 as f32, 8 as f32, 9 as f32, 10 as f32) as i32);
    chk(55, add10_double(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 9.0, 10.0) as i32);
    chk(0, {
        var buf: [200]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%d %.1f %.1f %.1f %d %d %.1f %d %d %.1f %d %d %.1f %d %d %.1f %.1f %.1f %.1f %d", 1, 1.0, 1.0, 1.0, 1, 1, 1.0, 1, 1, 1, 1, 1.0, 1, 1, 1.0, 1.0, 1.0, 1.0, 1);
        st.strcmp("1 1.0 1.0 1.0 1 1 1.0 1 1 1 1 1.0 1 1 1.0 1.0 1.0 1.0 1", (&buf[0]) as ptr const c_char) as i32
    });
    chk(4, many_args1(1, 2, 3, 4, 5, 6, 40, 10));
    chk(4, many_args2(1.0, 2.0, 3.0, 4.0, 5.0, 6.0, 7.0, 8.0, 40.0, 10.0) as i32);
    chk(8, many_args3(1, 2.0, 3, 4, 5.0, 6, 7.0, 8, 9.0, 10.0, 11.0, 12.0, 13, 14, 80, 10.0));
    chk(10, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test4(x, 0) });
    chk(20, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test4(x, 1) });
    chk(30, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test4(x, 2) });
    chk(40, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test4(x, 3) });
    chk(10, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test5(x, 0) });
    chk(20, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test5(x, 1) });
    chk(30, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test5(x, 2) });
    chk(10, { var x: Ty6 = Ty6 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar] }; struct_test6(x, 0) });
    chk(20, { var x: Ty6 = Ty6 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar] }; struct_test6(x, 1) });
    chk(30, { var x: Ty6 = Ty6 { a: [10 as c_uchar, 20 as c_uchar, 30 as c_uchar] }; struct_test6(x, 2) });
    chk(10, { var x: Ty7 = Ty7 { a: 10 as c_long, b: 20 as c_long, c: 30 as c_long }; struct_test7(x, 0) });
    chk(20, { var x: Ty7 = Ty7 { a: 10 as c_long, b: 20 as c_long, c: 30 as c_long }; struct_test7(x, 1) });
    chk(30, { var x: Ty7 = Ty7 { a: 10 as c_long, b: 20 as c_long, c: 30 as c_long }; struct_test7(x, 2) });
    chk(10, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test14(x, 0) });
    chk(20, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test14(x, 1) });
    chk(30, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test14(x, 2) });
    chk(40, { var x: Ty4 = Ty4 { a: 10, b: 20, c: 30 as c_short, d: 40 as c_char }; struct_test14(x, 3) });
    chk(10, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test15(x, 0) });
    chk(20, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test15(x, 1) });
    chk(30, { var x: Ty5 = Ty5 { a: 10, b: 20.0 as f32, c: 30.0 }; struct_test15(x, 2) });
    chk(10, struct_test24().a);
    chk(20, struct_test24().b);
    chk(30, struct_test24().c as i32);
    chk(40, struct_test24().d as i32);
    chk(10, struct_test25().a);
    chk(20, struct_test25().b as i32);
    chk(30, struct_test25().c as i32);
    chk(10, struct_test26().a[0] as i32);
    chk(20, struct_test26().a[1] as i32);
    chk(30, struct_test26().a[2] as i32);
    chk(10, struct_test27().a[0] as i32);
    chk(60, struct_test27().a[5] as i32);
    chk(100, struct_test27().a[9] as i32);
    chk(1, struct_test28().a[0] as i32);
    chk(5, struct_test28().a[4] as i32);
    chk(10, struct_test28().a[9] as i32);
    chk(15, struct_test28().a[14] as i32);
    chk(20, struct_test28().a[19] as i32);
    chk(10, struct_test34().a);
    chk(20, struct_test34().b);
    chk(30, struct_test34().c as i32);
    chk(40, struct_test34().d as i32);
    chk(10, struct_test35().a);
    chk(20, struct_test35().b as i32);
    chk(30, struct_test35().c as i32);
    chk(10, struct_test36().a[0] as i32);
    chk(20, struct_test36().a[1] as i32);
    chk(30, struct_test36().a[2] as i32);
    chk(10, struct_test37().a[0] as i32);
    chk(60, struct_test37().a[5] as i32);
    chk(100, struct_test37().a[9] as i32);
    chk(1, struct_test38().a[0] as i32);
    chk(5, struct_test38().a[4] as i32);
    chk(10, struct_test38().a[9] as i32);
    chk(15, struct_test38().a[14] as i32);
    chk(20, struct_test38().a[19] as i32);
    chk(5, add2(2, 3));
    chk(3, inline_fn());
    chk(0, {
        var buf: [100]c_char = [0, ..];
        var rr: c_int = io.sprintf((&buf[0]) as ptr c_char, "%Lf", (12.3 as f64));
        st.strncmp((&buf[0]) as ptr const c_char, "12.3", 4 as usize) as i32
    });
    chk(1, ((to_double(3.5)) == 3.5) as i32);
    chk(0, ((to_double(3.5)) == (3 as f64)) as i32);
    chk(1, (((5.0 as f64)) == (5.0 as f64)) as i32);
    chk(0, (((5.0 as f64)) == (5.2 as f64)) as i32);
    chk(1, ((to_ldouble((5.0 as f64) as i32)) == 5.0) as i32);
    chk(0, ((to_ldouble((5.0 as f64) as i32)) == 5.2) as i32);
    var r: c_int = io.printf("OK\n");
    return 0;
}