// source: refs/8cc/test/function.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expectf/expect_string macros are expanded by
// c-note: hand to abort-on-mismatch comparisons; print("...") is
// c-note: written as the printf of the same Testing text. Function
// c-note: prototypes (t6, t7, booltest1) become an extern "C"
// c-note: declaration for booltest1 only (SafeC has no bodiless
// c-note: declarations; definitions are ordered before use).
// c-note: booltest1 in function.c is prototyped int(int) while
// c-note: testmain.c defines it on a bool parameter; the prototype
// c-note: as written in this file is kept. Variadic t8 is concretised
// c-note: to its sole named parameter. (1 ? t1 : t6)() becomes an
// c-note: if-expression selecting the function value; (**p4)() is a
// c-note: plain p4() call. __func__/__FUNCTION__ are the literal
// c-note: "func_name". Function-local statics become file-scope vars
// c-note: (values and cross-call persistence preserved), with reads
// c-note: and writes inside unsafe. The bare test_funcdesg; statement
// c-note: is dropped. _Alignas(32) char char32 becomes a
// c-note: pragma(align(32)) c_char alias variable. Array parameters
// c-note: decay to ptr i32 (var parameters where stepped).
extern "C" {
    fn abort() -> void;
    fn booltest1(x: i32) -> i32;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
type FnVoid = () -> i32;
struct MyType { a: i32, b: i32, c: i32, d: i32 }
pragma(align(32)) type Al32Char = c_char;
var char32: Al32Char = 0 as Al32Char;
var ls_x: i32 = 1;
var ls_y: [2]c_char = ['2' as c_char, 0];
var ls_z: i32 = 0;
var ls3_x: i32 = 5;
var ls3_y: [2]c_char = ['8' as c_char, 0];
var ls3_z: i32 = 0;
fn t1() -> i32 {
    return 77;
}
fn t2(a: i32) -> void {
    if (((a) as i32) != ((79) as i32)) { abort(); };
}
fn t3(a: i32, b: i32, c: i32, d: i32, e: i32, f: i32) -> void {
    if (((a) as i32) != ((1) as i32)) { abort(); };
    if (((b) as i32) != ((2) as i32)) { abort(); };
    if (((c) as i32) != ((3) as i32)) { abort(); };
    if (((d) as i32) != ((4) as i32)) { abort(); };
    if (((e) as i32) != ((5) as i32)) { abort(); };
    if (((f) as i32) != ((6) as i32)) { abort(); };
}
fn t4a(p: ptr i32) -> i32 {
    var g: i32 = 0;
    unsafe {
        g = *p;
    }
    return g;
}
fn t4() -> void {
    var a: [1]i32 = [98];
    if (((t4a((&a[0]) as ptr i32)) as i32) != ((98) as i32)) { abort(); };
}
fn t5a(var p: ptr i32) -> void {
    var g: i32 = 0;
    unsafe {
        g = *p;
    }
    if (((g) as i32) != ((99) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = *p;
    }
    if (((g) as i32) != ((98) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = *p;
    }
    if (((g) as i32) != ((97) as i32)) { abort(); };
}
fn t5b(var p: ptr i32) -> void {
    var g: i32 = 0;
    unsafe {
        g = *p;
    }
    if (((g) as i32) != ((99) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = *p;
    }
    if (((g) as i32) != ((98) as i32)) { abort(); };
    unsafe {
        p = p + 1;
        g = *p;
    }
    if (((g) as i32) != ((97) as i32)) { abort(); };
}
fn t5() -> void {
    var a: [3]i32 = [0, 0, 0];
    var p: ptr i32 = (&a[0]) as ptr i32;
    unsafe {
        *p = 99;
        p = p + 1;
        *p = 98;
        p = p + 1;
        *p = 97;
    }
    t5a((&a[0]) as ptr i32);
    t5b((&a[0]) as ptr i32);
}
fn t6() -> i32 {
    return 3;
}
fn t7(a: i32, b: i32) -> i32 {
    return a * b;
}
fn t8(a: i32) -> void {
    if (((a) as i32) != ((23) as i32)) { abort(); };
}
fn t9() -> void {
    return;
}
fn t10(a: i32, b: f64) -> i32 {
    return ((a as f64) + b) as i32;
}
fn ptrtest1() -> i32 {
    return 55;
}
fn ptrtest2(a: i32) -> i32 {
    return a * 2;
}
fn ptrtest3(a: f32) -> f32 {
    return a * (2 as f32);
}
fn ptrtest4(f: (i32) -> i32, x: i32) -> i32 {
    return f(x);
}
fn func_ptr_call() -> void {
    if (((ptrtest3(2 as f32)) as f32) != ((4.0) as f32)) { abort(); };
    var p1: FnVoid = ptrtest1;
    if (((p1()) as i32) != ((55) as i32)) { abort(); };
    var p2: (i32) -> i32 = ptrtest2;
    if (((p2(55)) as i32) != ((110) as i32)) { abort(); };
    var p3: (f32) -> f32 = ptrtest3;
    if (((p3(2 as f32)) as f32) != ((4.0) as f32)) { abort(); };
    var p4: FnVoid = ptrtest1;
    if (((p4()) as i32) != ((55) as i32)) { abort(); };
    if (((ptrtest4(ptrtest2, 5)) as i32) != ((10) as i32)) { abort(); };
}
fn func_name() -> void {
    var fname: str = "func_name";
    unsafe { if (cs.strcmp((raw_ptr(fname) as ptr const c_char), ("func_name")) != 0 as c_int) { abort(); } };
    unsafe { if (cs.strcmp((raw_ptr(fname) as ptr const c_char), ("func_name")) != 0 as c_int) { abort(); } };
}
fn local_static2() -> i32 {
    var r: i32 = 0;
    var yd: i32 = 0;
    unsafe {
        r = ls_x;
        ls_x = ls_x + 1;
        yd = (ls_y[0] as i32) - ('0' as i32);
        ls_z = 3;
        r = r + yd + ls_z;
    }
    return r;
}
fn local_static3() -> void {
    unsafe {
        ls3_z = 100;
    }
}
fn local_static() -> void {
    if (((local_static2()) as i32) != ((6) as i32)) { abort(); };
    if (((local_static2()) as i32) != ((7) as i32)) { abort(); };
    local_static3();
    if (((local_static2()) as i32) != ((8) as i32)) { abort(); };
}
fn empty() -> void {
}
fn empty2() -> void {
}
fn booltest2(x: i32) -> bool {
    return x != 0;
}
fn test_bool() -> void {
    if (((booltest1(256)) as i32) != ((0) as i32)) { abort(); };
    if (((booltest1(257)) as i32) != ((1) as i32)) { abort(); };
    if (((booltest2(512)) as i32) != ((1) as i32)) { abort(); };
    if (((booltest2(513)) as i32) != ((1) as i32)) { abort(); };
}
fn sum(x: MyType) -> i32 {
    return x.a + x.b + x.c + x.d;
}
fn test_struct() -> void {
    var mt: MyType = MyType { a: 2, b: 3, c: 4, d: 5 };
    if (((sum(mt)) as i32) != ((14) as i32)) { abort(); };
}
fn test_funcdesg() -> void {
}
type t6_t = FnVoid;
fn retfunc() -> t6_t {
    return t6;
}
fn retfunc2() -> t6_t {
    return t6;
}
fn testmain() -> void {
    io.printf("Testing function ... ");;
    if (((t1()) as i32) != ((77) as i32)) { abort(); };
    t2(79);
    t3(1, 2, 3, 4, 5, 6);
    t4();
    t5();
    if (((t6()) as i32) != ((3) as i32)) { abort(); };
    if (((t7(3, 4)) as i32) != ((12) as i32)) { abort(); };
    var fp1: FnVoid = if 1 != 0 { t1 } else { t6 };
    if (((fp1()) as i32) != ((77) as i32)) { abort(); };
    var fp0: FnVoid = if 0 != 0 { t1 } else { t6 };
    if (((fp0()) as i32) != ((3) as i32)) { abort(); };
    t8(23);
    t9();
    if (((t10(3, 4.0)) as i32) != ((7) as i32)) { abort(); };
    func_ptr_call();
    func_name();
    local_static();
    empty();
    empty2();
    test_bool();
    test_struct();
    test_funcdesg();
    if (((retfunc()()) as i32) != ((3) as i32)) { abort(); };
    if (((retfunc2()()) as i32) != ((3) as i32)) { abort(); };
}
