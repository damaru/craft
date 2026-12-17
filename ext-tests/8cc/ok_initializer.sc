// source: refs/8cc/test/initializer.c
// tags: portable c99 needs-libc needs-cpp
// c-note: test.h expect/expect_string macros are expanded by hand to
// c-note: abort-on-mismatch comparisons; print("...") is written as the
// c-note: printf of the same Testing text. Brace-elided and designated
// c-note: initialisers are written as the explicit full aggregates C
// c-note: constructs (zero-filled omitted members, nested subobjects
// c-note: spelled out), including the complex-designator cases worked
// c-note: out element by element. verify/verify_short read through
// c-note: ptr parameters inside unsafe. Anonymous structs/unions are
// c-note: named at item level (InitW, InitN*, InitAB/XY/XYZ, InitCx*,
// c-note: InitTag, InitAnon, InitU3/InitV3 with the anonymous union
// c-note: member accessed as .u). The typedef int A[] sizes are
// c-note: concretised per variable. Excess initialiser elements in
// c-note: test_excessive are dropped, as in C.
extern "C" {
    fn abort() -> void;
}
use io = cinclude("stdio.h");
use cs = cinclude("string.h");
struct InitW { a: [3]i32, b: i32 }
struct InitNIn { a: i32, b: i32 }
struct InitNY { c: [8]c_char }
struct InitNMid { x: InitNIn, y: InitNY }
struct InitNOut { w: InitNMid }
struct InitAB { a: i32, b: i32 }
struct InitXY { x: i32, y: i32 }
struct InitXYZ { x: i32, y: i32, z: i32 }
struct InitCxIn { a: i32, b: i32 }
struct InitCxOut { x: [3]InitCxIn }
struct InitY3 { a: i32, b: [3]i32 }
struct InitTag { x: i32, y: i32 }
struct InitAnon { x: i32, y: i32 }
union InitU3 { x: i32, y: i32 }
struct InitV3 { u: InitU3 }
fn verify(expected: ptr i32, got: ptr i32, len: i32) -> void {
    var ge: i32 = 0;
    var gg: i32 = 0;
    for (var vi: i32 = 0; vi < len; vi += 1) {
        unsafe {
            ge = expected[vi as usize];
            gg = got[vi as usize];
        }
        if (((gg) as i32) != ((ge) as i32)) { abort(); };
    }
}
fn verify_short(expected: ptr c_short, got: ptr c_short, len: i32) -> void {
    var ge: i32 = 0;
    var gg: i32 = 0;
    for (var vj: i32 = 0; vj < len; vj += 1) {
        unsafe {
            ge = expected[vj as usize] as i32;
            gg = got[vj as usize] as i32;
        }
        if (((gg) as i32) != ((ge) as i32)) { abort(); };
    }
}
fn test_array() -> void {
    var x: [3]i32 = [1, 3, 5];
    if (((x[0]) as i32) != ((1) as i32)) { abort(); };
    if (((x[1]) as i32) != ((3) as i32)) { abort(); };
    if (((x[2]) as i32) != ((5) as i32)) { abort(); };
    var ye: [12]i32 = [1, 3, 5, 2, 4, 6, 3, 5, 7, 0, 0, 0];
    var y1: [4][3]i32 = [[1, 3, 5], [2, 4, 6], [3, 5, 7], [0, 0, 0]];
    verify((&ye[0]) as ptr i32, (&y1[0][0]) as ptr i32, 12);
    var y2: [4][3]i32 = [[1, 3, 5], [2, 4, 6], [3, 5, 7], [0, 0, 0]];
    verify((&ye[0]) as ptr i32, (&y2[0][0]) as ptr i32, 12);
    var ze: [12]i32 = [1, 0, 0, 2, 0, 0, 3, 0, 0, 4, 0, 0];
    var z: [4][3]i32 = [[1, 0, 0], [2, 0, 0], [3, 0, 0], [4, 0, 0]];
    verify((&ze[0]) as ptr i32, (&z[0][0]) as ptr i32, 12);
    var qe: [24]c_short = [1 as c_short, 0, 0, 0, 0, 0, 2 as c_short, 3 as c_short, 0, 0, 0, 0, 4 as c_short, 5 as c_short, 6 as c_short, 0, 0, 0, 0, 0, 0, 0, 0, 0];
    var q: [4][3][2]c_short = [[[1 as c_short, 0], [0, 0], [0, 0]], [[2 as c_short, 3 as c_short], [0, 0], [0, 0]], [[4 as c_short, 5 as c_short], [6 as c_short, 0], [0, 0]], [[0, 0], [0, 0], [0, 0]]];
    verify_short((&qe[0]) as ptr c_short, (&q[0][0][0]) as ptr c_short, 24);
    var a: [1]i32 = [3];
    if (((a[0]) as i32) != ((3) as i32)) { abort(); };
}
fn test_string() -> void {
    var s: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0];
    unsafe { if (cs.strcmp(((&s[0]) as ptr const c_char), ("abc")) != 0 as c_int) { abort(); } };
    var t: [4]c_char = ['d' as c_char, 'e' as c_char, 'f' as c_char, 0];
    unsafe { if (cs.strcmp(((&t[0]) as ptr const c_char), ("def")) != 0 as c_int) { abort(); } };
}
fn test_struct() -> void {
    var we: [8]i32 = [1, 0, 0, 0, 2, 0, 0, 0];
    var w: [2]InitW = [InitW { a: [1, 0, 0], b: 0 }, InitW { a: [2, 0, 0], b: 0 }];
    var wp: ptr i32 = null;
    unsafe {
        wp = (&w[0]) as ptr i32;
    }
    verify((&we[0]) as ptr i32, wp, 8);
}
fn test_primitive() -> void {
    var a: i32 = 59;
    if (((a) as i32) != ((59) as i32)) { abort(); };
}
fn test_nested() -> void {
    var v: InitNOut = InitNOut { w: InitNMid { x: InitNIn { a: 1, b: 2 }, y: InitNY { c: [3 as c_char, 4 as c_char, 5 as c_char, 6 as c_char, 7 as c_char, 8 as c_char, 9 as c_char, 10 as c_char] } } };
    if (((v.w.x.a) as i32) != ((1) as i32)) { abort(); };
    if (((v.w.x.b) as i32) != ((2) as i32)) { abort(); };
    if (((v.w.y.c[0]) as i32) != ((3) as i32)) { abort(); };
    if (((v.w.y.c[7]) as i32) != ((10) as i32)) { abort(); };
}
fn test_array_designator() -> void {
    var v: [3]i32 = [0, 5, 0];
    if (((v[0]) as i32) != ((0) as i32)) { abort(); };
    if (((v[1]) as i32) != ((5) as i32)) { abort(); };
    if (((v[2]) as i32) != ((0) as i32)) { abort(); };
    var x: [2]InitAB = [InitAB { a: 0, b: 0 }, InitAB { a: 1, b: 2 }];
    if (((x[0].a) as i32) != ((0) as i32)) { abort(); };
    if (((x[0].b) as i32) != ((0) as i32)) { abort(); };
    if (((x[1].a) as i32) != ((1) as i32)) { abort(); };
    if (((x[1].b) as i32) != ((2) as i32)) { abort(); };
    var x2: [3]InitAB = [InitAB { a: 0, b: 0 }, InitAB { a: 1, b: 2 }, InitAB { a: 3, b: 4 }];
    if (((x2[0].a) as i32) != ((0) as i32)) { abort(); };
    if (((x2[0].b) as i32) != ((0) as i32)) { abort(); };
    if (((x2[1].a) as i32) != ((1) as i32)) { abort(); };
    if (((x2[1].b) as i32) != ((2) as i32)) { abort(); };
    if (((x2[2].a) as i32) != ((3) as i32)) { abort(); };
    if (((x2[2].b) as i32) != ((4) as i32)) { abort(); };
    var x3: [3]i32 = [1, 2, 3];
    if (((x3[0]) as i32) != ((1) as i32)) { abort(); };
    if (((x3[1]) as i32) != ((2) as i32)) { abort(); };
    if (((x3[2]) as i32) != ((3) as i32)) { abort(); };
}
fn test_struct_designator() -> void {
    var v1: InitXY = InitXY { x: 5, y: 1 };
    if (((v1.x) as i32) != ((5) as i32)) { abort(); };
    if (((v1.y) as i32) != ((1) as i32)) { abort(); };
    var v2: InitXY = InitXY { x: 0, y: 7 };
    if (((v2.y) as i32) != ((7) as i32)) { abort(); };
    var v3: InitXYZ = InitXYZ { x: 0, y: 12, z: 17 };
    if (((v3.y) as i32) != ((12) as i32)) { abort(); };
    if (((v3.z) as i32) != ((17) as i32)) { abort(); };
}
fn test_complex_designator() -> void {
    var y: [2]InitCxOut = [InitCxOut { x: [InitCxIn { a: 0, b: 0 }, InitCxIn { a: 0, b: 0 }, InitCxIn { a: 0, b: 10 }] }, InitCxOut { x: [InitCxIn { a: 11, b: 5 }, InitCxIn { a: 6, b: 7 }, InitCxIn { a: 8, b: 9 }] }];
    if (((y[0].x[0].a) as i32) != ((0) as i32)) { abort(); };
    if (((y[0].x[0].b) as i32) != ((0) as i32)) { abort(); };
    if (((y[0].x[1].a) as i32) != ((0) as i32)) { abort(); };
    if (((y[0].x[1].b) as i32) != ((0) as i32)) { abort(); };
    if (((y[0].x[2].a) as i32) != ((0) as i32)) { abort(); };
    if (((y[0].x[2].b) as i32) != ((10) as i32)) { abort(); };
    if (((y[1].x[0].a) as i32) != ((11) as i32)) { abort(); };
    if (((y[1].x[0].b) as i32) != ((5) as i32)) { abort(); };
    if (((y[1].x[1].a) as i32) != ((6) as i32)) { abort(); };
    if (((y[1].x[1].b) as i32) != ((7) as i32)) { abort(); };
    if (((y[1].x[2].a) as i32) != ((8) as i32)) { abort(); };
    if (((y[1].x[2].b) as i32) != ((9) as i32)) { abort(); };
    var y2: [2][3]i32 = [[1, 0, 0], [3, 0, 0]];
    if (((y2[0][0]) as i32) != ((1) as i32)) { abort(); };
    if (((y2[1][0]) as i32) != ((3) as i32)) { abort(); };
    var y3: InitY3 = InitY3 { a: 1, b: [10, 11, 0] };
    if (((y3.a) as i32) != ((1) as i32)) { abort(); };
    if (((y3.b[0]) as i32) != ((10) as i32)) { abort(); };
    if (((y3.b[1]) as i32) != ((11) as i32)) { abort(); };
    if (((y3.b[2]) as i32) != ((0) as i32)) { abort(); };
}
fn test_zero() -> void {
    var v0: InitTag = InitTag { x: 6, y: 0 };
    if (((v0.x) as i32) != ((6) as i32)) { abort(); };
    if (((v0.y) as i32) != ((0) as i32)) { abort(); };
    var v1: InitAnon = InitAnon { x: 6, y: 0 };
    if (((v1.x) as i32) != ((6) as i32)) { abort(); };
    if (((v1.y) as i32) != ((0) as i32)) { abort(); };
    var v2: InitAnon = InitAnon { x: 0, y: 3 };
    if (((v2.x) as i32) != ((0) as i32)) { abort(); };
    if (((v2.y) as i32) != ((3) as i32)) { abort(); };
    var v3: InitV3 = InitV3 { u: InitU3 { x: 61 } };
    var g: i32 = 0;
    unsafe {
        g = v3.u.x;
    }
    if (((g) as i32) != ((61) as i32)) { abort(); };
}
fn test_typedef() -> void {
    var a: [2]i32 = [1, 2];
    var b: [3]i32 = [3, 4, 5];
    if (((sizeof(typeof(a)) / sizeof(typeof(a[0]))) as usize) != ((2) as usize)) { abort(); };
    if (((sizeof(typeof(b)) / sizeof(typeof(b[0]))) as usize) != ((3) as usize)) { abort(); };
}
fn test_excessive() -> void {
    var x1c: [3]c_char = [1 as c_char, 2 as c_char, 3 as c_char];
    if (((sizeof(typeof(x1c))) as usize) != ((3) as usize)) { abort(); };
    var x2c: [3]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char];
    if (((sizeof(typeof(x2c))) as usize) != ((3) as usize)) { abort(); };
    if (((cs.strncmp("abc", (&x2c[0]) as ptr const c_char, 3 as usize)) as i32) != ((0) as i32)) { abort(); };
}
fn testmain() -> void {
    io.printf("Testing initializer ... ");;
    test_array();
    test_string();
    test_struct();
    test_primitive();
    test_nested();
    test_array_designator();
    test_struct_designator();
    test_complex_designator();
    test_zero();
    test_typedef();
    test_excessive();
}
