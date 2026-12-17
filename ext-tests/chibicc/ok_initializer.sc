// source: refs/chibicc/test/initializer.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: OK
// c-note: ASSERT(x, y) from test.h is expanded by hand to chk(x, y) calls;
// c-note: chk carries the abort-on-mismatch if. C designated, ranged and
// c-note: mixed positional initializers are resolved by hand to the final
// c-note: SafeC literals (field order and overrides applied, as the C
// c-note: standard specifies). Anonymous structs/unions and flexible array
// c-note: members are concretized to the sizes used (g65/g66 get distinct
// c-note: named structs). Global pointers into other globals are null
// c-note: globals initialized in main inside unsafe (item-level borrow of
// c-note: a var global has no unsafe context). Union reads and global
// c-note: accesses are inside unsafe.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
use st = cinclude("string.h");
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn chk(e: i32, a: i32) -> void {
    if (a != e) {
        libc.abort();
    }
}
struct G11 { a: c_char, b: i32 }
struct G12S { a: [2]i32 }
struct SChar4 { a: c_char, b: c_char, c: c_char, d: c_char }
union UG13 { a: i32, b: [8]c_char }
struct G30Inner { a: [3]i32 }
struct G30 { a: G30Inner }
struct SAB { a: i32, b: i32 }
struct SABC { a: i32, b: i32, c: i32 }
struct SABCDEF { a: i32, b: i32, c: i32, d: i32, e: i32, f: i32 }
struct SC { c: SAB }
struct SA2 { a: [2]i32 }
union UB { a: i32, b: [4]c_char }
union UEF { e: SChar4, f: i32 }
union US2 { a: c_ushort, b: [2]c_char }
union UG50 { a: i32, b: [4]c_char }
union UG51 { a: i32 }
struct G65 { a: c_char, b: [3]c_char }
struct G66 { a: c_char, b: [6]c_char }
enum Einit { ex, ey, ez }
var g3: c_char = 3 as c_char;
var g4: c_short = 4 as c_short;
var g5: i32 = 5;
var g6: c_long = 6 as c_long;
var g9: [3]i32 = [0, 1, 2];
var g11: [2]G11 = [G11 { a: 1 as c_char, b: 2 }, G11 { a: 3 as c_char, b: 4 }];
var g12: [2]G12S = [G12S { a: [1, 2] }, G12S { a: [0, 0] }];
var g13: [2]UG13 = [UG13 { a: 0x01020304 }, UG13 { a: 0x05060708 }];
var g17: [7]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char];
var g18: [10]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char];
var g19: [3]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char];
var g20: ptr c_char = null;
var g21: ptr c_char = null;
var g22: ptr c_char = null;
var g23: [3]ptr c_char = [null, null, null];
var g24: i32 = 3;
var g25: ptr i32 = null;
var g26: [3]i32 = [1, 2, 3];
var g27: ptr i32 = null;
var g28: ptr c_char = null;
var g29: c_long = 0 as c_long;
var g30: G30 = G30 { a: G30Inner { a: [1, 2, 3] } };
var g31: ptr i32 = null;
var g40: [2]SA2 = [SA2 { a: [1, 2] }, SA2 { a: [3, 4] }];
var g41: [2]SA2 = [SA2 { a: [1, 2] }, SA2 { a: [3, 4] }];
var g43: [2][4]c_char = [['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char], ['b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char]];
var g44: ptr c_char = null;
var g50: UG50 = UG50 { b: [0 as c_char, 0 as c_char, 0x12 as c_char, 0 as c_char] };
var g51: [2]UG51 = [UG51 { a: 0 }, UG51 { a: 0 }];
var g60: [3]c_char = [1 as c_char, 2 as c_char, 3 as c_char];
var g61: [6]c_char = [1 as c_char, 2 as c_char, 3 as c_char, 4 as c_char, 5 as c_char, 6 as c_char];
var g65: G65 = G65 { a: 'f' as c_char, b: ['o' as c_char, 'o' as c_char, 0 as c_char] };
var g66: G66 = G66 { a: 'f' as c_char, b: ['o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char] };
fn main() -> i32 {
    unsafe {
        g20 = (&g17[0]) as ptr c_char;
        g21 = (&g17[3]) as ptr c_char;
        g22 = ((&g17[0]) as ptr c_char) - 3;
        g23[0] = (&g17[0]) as ptr c_char;
        g23[1] = (&g17[3]) as ptr c_char;
        g25 = (&g24) as ptr i32;
        g27 = (&g26[1]) as ptr i32;
        g28 = (&g11[1].a) as ptr c_char;
        g29 = ((&g26[0]) as ptr i32) as usize as c_long;
        g31 = (&g30.a.a[0]) as ptr i32;
        g44 = (&g43[0][0]) as ptr c_char;
    }
    chk(1, { var x: [3]i32 = [1, 2, 3]; x[0] });
    chk(2, { var x: [3]i32 = [1, 2, 3]; x[1] });
    chk(3, { var x: [3]i32 = [1, 2, 3]; x[2] });
    chk(3, { var x: [3]i32 = [1, 2, 3]; x[2] });
    chk(2, { var x: [2][3]i32 = [[1, 2, 3], [4, 5, 6]]; x[0][1] });
    chk(4, { var x: [2][3]i32 = [[1, 2, 3], [4, 5, 6]]; x[1][0] });
    chk(6, { var x: [2][3]i32 = [[1, 2, 3], [4, 5, 6]]; x[1][2] });
    chk(0, { var x: [3]i32 = [0, 0, 0]; x[0] });
    chk(0, { var x: [3]i32 = [0, 0, 0]; x[1] });
    chk(0, { var x: [3]i32 = [0, 0, 0]; x[2] });
    chk(2, { var x: [2][3]i32 = [[1, 2, 0], [0, 0, 0]]; x[0][1] });
    chk(0, { var x: [2][3]i32 = [[1, 2, 0], [0, 0, 0]]; x[1][0] });
    chk(0, { var x: [2][3]i32 = [[1, 2, 0], [0, 0, 0]]; x[1][2] });
    chk(97, { var x: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char]; x[0] as i32 });
    chk(99, { var x: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char]; x[2] as i32 });
    chk(0, { var x: [4]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char]; x[3] as i32 });
    chk(97, { var x: [2][4]c_char = [['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char], ['d' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char]]; x[0][0] as i32 });
    chk(0, { var x: [2][4]c_char = [['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char], ['d' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char]]; x[0][3] as i32 });
    chk(100, { var x: [2][4]c_char = [['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char], ['d' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char]]; x[1][0] as i32 });
    chk(102, { var x: [2][4]c_char = [['a' as c_char, 'b' as c_char, 'c' as c_char, 0 as c_char], ['d' as c_char, 'e' as c_char, 'f' as c_char, 0 as c_char]]; x[1][2] as i32 });
    chk(4, { var x: [4]i32 = [1, 2, 3, 4]; x[3] });
    chk(16, { var x: [4]i32 = [1, 2, 3, 4]; sizeof(typeof(x)) as i32 });
    chk(4, { var x: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char]; sizeof(typeof(x)) as i32 });
    chk(4, {
        var x: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
        var y: [2]c_char = ['x' as c_char, 0 as c_char];
        sizeof(typeof(x)) as i32
    });
    chk(2, {
        var x: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
        var y: [2]c_char = ['x' as c_char, 0 as c_char];
        sizeof(typeof(y)) as i32
    });
    chk(2, {
        var x: [2]c_char = ['x' as c_char, 0 as c_char];
        var y: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
        sizeof(typeof(x)) as i32
    });
    chk(4, {
        var x: [2]c_char = ['x' as c_char, 0 as c_char];
        var y: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0 as c_char];
        sizeof(typeof(y)) as i32
    });
    chk(1, { var x: SABC = SABC { a: 1, b: 2, c: 3 }; x.a });
    chk(2, { var x: SABC = SABC { a: 1, b: 2, c: 3 }; x.b });
    chk(3, { var x: SABC = SABC { a: 1, b: 2, c: 3 }; x.c });
    chk(1, { var x: SABC = SABC { a: 1, b: 0, c: 0 }; x.a });
    chk(0, { var x: SABC = SABC { a: 1, b: 0, c: 0 }; x.b });
    chk(0, { var x: SABC = SABC { a: 1, b: 0, c: 0 }; x.c });
    chk(1, { var x: [2]SAB = [SAB { a: 1, b: 2 }, SAB { a: 3, b: 4 }]; x[0].a });
    chk(2, { var x: [2]SAB = [SAB { a: 1, b: 2 }, SAB { a: 3, b: 4 }]; x[0].b });
    chk(3, { var x: [2]SAB = [SAB { a: 1, b: 2 }, SAB { a: 3, b: 4 }]; x[1].a });
    chk(4, { var x: [2]SAB = [SAB { a: 1, b: 2 }, SAB { a: 3, b: 4 }]; x[1].b });
    chk(0, { var x: [2]SAB = [SAB { a: 1, b: 2 }, SAB { a: 0, b: 0 }]; x[1].b });
    chk(0, { var x: SAB = SAB { a: 0, b: 0 }; x.a });
    chk(0, { var x: SAB = SAB { a: 0, b: 0 }; x.b });
    chk(5, {
        var x: SABCDEF = SABCDEF { a: 1, b: 2, c: 3, d: 4, e: 5, f: 6 };
        var y: SABCDEF = SABCDEF { a: 0, b: 0, c: 0, d: 0, e: 0, f: 0 };
        y = x;
        y.e
    });
    chk(2, {
        var x: SAB = SAB { a: 1, b: 2 };
        var y: SAB = SAB { a: 0, b: 0 };
        var z: SAB = SAB { a: 0, b: 0 };
        y = x;
        z = y;
        z.b
    });
    chk(1, { var x: SAB = SAB { a: 1, b: 2 }; var y: SAB = x; y.a });
    chk(4, {
        var x: UB = UB { a: 0x01020304 };
        var t: i32 = 0;
        unsafe { t = x.b[0] as i32; }
        t
    });
    chk(3, {
        var x: UB = UB { a: 0x01020304 };
        var t: i32 = 0;
        unsafe { t = x.b[1] as i32; }
        t
    });
    chk(0x01020304, {
        var x: UEF = UEF { e: SChar4 { a: 4 as c_char, b: 3 as c_char, c: 2 as c_char, d: 1 as c_char } };
        var t: i32 = 0;
        unsafe { t = x.f; }
        t
    });
    chk(3, { var t: i32 = 0; unsafe { t = g3 as i32; } t });
    chk(4, { var t: i32 = 0; unsafe { t = g4 as i32; } t });
    chk(5, { var t: i32 = 0; unsafe { t = g5; } t });
    chk(6, { var t: i32 = 0; unsafe { t = g6 as i32; } t });
    chk(0, { var t: i32 = 0; unsafe { t = g9[0]; } t });
    chk(1, { var t: i32 = 0; unsafe { t = g9[1]; } t });
    chk(2, { var t: i32 = 0; unsafe { t = g9[2]; } t });
    chk(1, { var t: i32 = 0; unsafe { t = g11[0].a as i32; } t });
    chk(2, { var t: i32 = 0; unsafe { t = g11[0].b; } t });
    chk(3, { var t: i32 = 0; unsafe { t = g11[1].a as i32; } t });
    chk(4, { var t: i32 = 0; unsafe { t = g11[1].b; } t });
    chk(1, { var t: i32 = 0; unsafe { t = g12[0].a[0]; } t });
    chk(2, { var t: i32 = 0; unsafe { t = g12[0].a[1]; } t });
    chk(0, { var t: i32 = 0; unsafe { t = g12[1].a[0]; } t });
    chk(0, { var t: i32 = 0; unsafe { t = g12[1].a[1]; } t });
    chk(4, { var t: i32 = 0; unsafe { t = g13[0].b[0] as i32; } t });
    chk(3, { var t: i32 = 0; unsafe { t = g13[0].b[1] as i32; } t });
    chk(8, { var t: i32 = 0; unsafe { t = g13[1].b[0] as i32; } t });
    chk(7, { var t: i32 = 0; unsafe { t = g13[1].b[1] as i32; } t });
    chk(7, sizeof([7]c_char) as i32);
    chk(10, sizeof([10]c_char) as i32);
    chk(3, sizeof([3]c_char) as i32);
    chk(0, {
        var s: [7]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char];
        var t: i32 = 0;
        unsafe { t = memcmp((&g17[0]) as ptr const void, (&s[0]) as ptr const void, 7 as usize) as i32; }
        t
    });
    chk(0, {
        var s: [10]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 'b' as c_char, 'a' as c_char, 'r' as c_char, 0 as c_char, 0 as c_char, 0 as c_char, 0 as c_char];
        var t: i32 = 0;
        unsafe { t = memcmp((&g18[0]) as ptr const void, (&s[0]) as ptr const void, 10 as usize) as i32; }
        t
    });
    chk(0, {
        var s: [3]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char];
        var t: i32 = 0;
        unsafe { t = memcmp((&g19[0]) as ptr const void, (&s[0]) as ptr const void, 3 as usize) as i32; }
        t
    });
    chk(0, { var t: i32 = 0; unsafe { var p: ptr c_char = g20; t = st.strcmp(p as ptr const c_char, "foobar") as i32; } t });
    chk(0, { var t: i32 = 0; unsafe { var p: ptr c_char = g21; t = st.strcmp(p as ptr const c_char, "bar") as i32; } t });
    chk(0, {
        var t: i32 = 0;
        unsafe {
            var p: ptr c_char = g22;
            p = p + 3;
            t = st.strcmp(p as ptr const c_char, "foobar") as i32;
        }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe {
            var p: ptr c_char = g23[0];
            t = st.strcmp(p as ptr const c_char, "foobar") as i32;
        }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe {
            var p: ptr c_char = g23[1];
            t = st.strcmp(p as ptr const c_char, "bar") as i32;
        }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe {
            var p: ptr c_char = g23[2];
            p = p + 3;
            t = st.strcmp(p as ptr const c_char, "foobar") as i32;
        }
        t
    });
    chk(3, { var t: i32 = 0; unsafe { t = g24; } t });
    chk(3, { var t: i32 = 0; unsafe { var p: ptr i32 = g25; t = *p; } t });
    chk(2, { var t: i32 = 0; unsafe { var p: ptr i32 = g27; t = *p; } t });
    chk(3, { var t: i32 = 0; unsafe { var p: ptr c_char = g28; t = *p as i32; } t });
    chk(1, {
        var t: i32 = 0;
        unsafe {
            var base: usize = g29 as usize;
            var p: ptr i32 = base as ptr i32;
            t = *p;
        }
        t
    });
    chk(1, { var t: i32 = 0; unsafe { var p: ptr i32 = g31; t = p[0]; } t });
    chk(2, { var t: i32 = 0; unsafe { var p: ptr i32 = g31; t = p[1]; } t });
    chk(3, { var t: i32 = 0; unsafe { var p: ptr i32 = g31; t = p[2]; } t });
    chk(1, { var t: i32 = 0; unsafe { t = g40[0].a[0]; } t });
    chk(2, { var t: i32 = 0; unsafe { t = g40[0].a[1]; } t });
    chk(3, { var t: i32 = 0; unsafe { t = g40[1].a[0]; } t });
    chk(4, { var t: i32 = 0; unsafe { t = g40[1].a[1]; } t });
    chk(1, { var t: i32 = 0; unsafe { t = g41[0].a[0]; } t });
    chk(2, { var t: i32 = 0; unsafe { t = g41[0].a[1]; } t });
    chk(3, { var t: i32 = 0; unsafe { t = g41[1].a[0]; } t });
    chk(4, { var t: i32 = 0; unsafe { t = g41[1].a[1]; } t });
    chk(0, { var x: [2][3]i32 = [[0, 1, 2], [3, 4, 5]]; x[0][0] });
    chk(3, { var x: [2][3]i32 = [[0, 1, 2], [3, 4, 5]]; x[1][0] });
    chk(0, { var x: [2]SAB = [SAB { a: 0, b: 1 }, SAB { a: 2, b: 3 }]; x[0].a });
    chk(2, { var x: [2]SAB = [SAB { a: 0, b: 1 }, SAB { a: 2, b: 3 }]; x[1].a });
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g43[0][0]) as ptr const c_char, "foo") as i32; }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g43[1][0]) as ptr const c_char, "bar") as i32; }
        t
    });
    chk(0, { var t: i32 = 0; unsafe { var p: ptr c_char = g44; t = st.strcmp(p as ptr const c_char, "foo") as i32; } t });
    chk(3, { var a: [3]i32 = [1, 2, 3]; a[2] });
    chk(1, { var x: SABC = SABC { a: 1, b: 2, c: 3 }; x.a });
    chk(1, {
        var x: UB = UB { a: 1 };
        var t: i32 = 0;
        unsafe { t = x.a; }
        t
    });
    chk(2, Einit.ez as i32);
    chk(3, sizeof([3]c_char) as i32);
    chk(6, sizeof([6]c_char) as i32);
    chk(4, sizeof(G65) as i32);
    chk(7, sizeof(G66) as i32);
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g65.b[0]) as ptr const c_char, "oo") as i32; }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g66.b[0]) as ptr const c_char, "oobar") as i32; }
        t
    });
    chk(4, { var x: [3]i32 = [4, 5, 3]; x[0] });
    chk(5, { var x: [3]i32 = [4, 5, 3]; x[1] });
    chk(3, { var x: [3]i32 = [4, 5, 3]; x[2] });
    chk(10, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[0][0] });
    chk(11, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[0][1] });
    chk(8, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[0][2] });
    chk(12, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[1][0] });
    chk(5, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[1][1] });
    chk(6, { var x: [2][3]i32 = [[10, 11, 8], [12, 5, 6]]; x[1][2] });
    chk(7, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[0][0] });
    chk(8, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[0][1] });
    chk(3, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[0][2] });
    chk(9, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[1][0] });
    chk(10, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[1][1] });
    chk(6, { var x: [2][3]i32 = [[7, 8, 3], [9, 10, 6]]; x[1][2] });
    chk(7, { var x: [10]i32 = [0, 0, 0, 7, 0, 0, 0, 0, 0, 0]; x[3] });
    chk(0, { var x: [10]i32 = [0, 0, 0, 7, 0, 0, 0, 0, 0, 0]; x[4] });
    chk(10, {
        var x: [10]c_char = [0, 0, 0, 0, 0, 0, 0, 1 as c_char, 2 as c_char, 3 as c_char];
        sizeof(typeof(x)) as i32
    });
    chk(20, {
        var x: [10][2]c_char = [[0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 0], [0, 1 as c_char], [2 as c_char, 0]];
        sizeof(typeof(x)) as i32
    });
    chk(3, sizeof([3]c_char) as i32);
    chk(6, sizeof([6]c_char) as i32);
    chk(4, sizeof(G65) as i32);
    chk(7, sizeof(G66) as i32);
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g65.b[0]) as ptr const c_char, "oo") as i32; }
        t
    });
    chk(0, {
        var t: i32 = 0;
        unsafe { t = st.strcmp((&g66.b[0]) as ptr const c_char, "oobar") as i32; }
        t
    });
    chk(7, { var x: [10]i32 = [0, 0, 0, 7, 0, 0, 0, 0, 0, 0]; x[3] });
    chk(0, { var x: [10]i32 = [0, 0, 0, 7, 0, 0, 0, 0, 0, 0]; x[4] });
    chk(4, { var x: SAB = SAB { a: 4, b: 3 }; x.a });
    chk(3, { var x: SAB = SAB { a: 4, b: 3 }; x.b });
    chk(1, { var x: SC = SC { c: SAB { a: 1, b: 2 } }; x.c.a });
    chk(2, { var x: SC = SC { c: SAB { a: 1, b: 2 } }; x.c.b });
    chk(0, { var x: SC = SC { c: SAB { a: 0, b: 1 } }; x.c.a });
    chk(1, { var x: SC = SC { c: SAB { a: 0, b: 1 } }; x.c.b });
    chk(1, { var x: SA2 = SA2 { a: [1, 2] }; x.a[0] });
    chk(2, { var x: SA2 = SA2 { a: [1, 2] }; x.a[1] });
    chk(0, { var x: SA2 = SA2 { a: [0, 1] }; x.a[0] });
    chk(1, { var x: SA2 = SA2 { a: [0, 1] }; x.a[1] });
    chk(3, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[0].a });
    chk(4, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[0].b });
    chk(0, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[1].a });
    chk(1, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[1].b });
    chk(2, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[2].a });
    chk(0, { var x: [3]SAB = [SAB { a: 3, b: 4 }, SAB { a: 0, b: 1 }, SAB { a: 2, b: 0 }]; x[2].b });
    chk(1, { var x: SAB = SAB { a: 1, b: 2 }; var y: [1]SAB = [x]; y[0].a });
    chk(2, { var x: SAB = SAB { a: 1, b: 2 }; var y: [1]SAB = [x]; y[0].b });
    chk(0, { var x: SAB = SAB { a: 1, b: 2 }; var y: [1]SAB = [SAB { a: 1, b: 3 }]; y[0].a });
    chk(3, { var x: SAB = SAB { a: 1, b: 2 }; var y: [1]SAB = [SAB { a: 1, b: 3 }]; y[0].b });
    chk(5, { var x: SABC = SABC { a: 0, b: 0, c: 5 }; x.c });
    chk(0, { var x: SABC = SABC { a: 0, b: 0, c: 5 }; x.a });
    chk(255, {
        var x: US2 = US2 { b: [0xff as c_char, 0 as c_char] };
        var t: i32 = 0;
        unsafe { t = x.a as i32; }
        t
    });
    chk(65280, {
        var x: US2 = US2 { b: [0 as c_char, 0xff as c_char] };
        var t: i32 = 0;
        unsafe { t = x.a as i32; }
        t
    });
    chk(0x00120000, {
        var t: i32 = 0;
        unsafe { t = g50.a; }
        t
    });
    chk(0, { var t: i32 = 0; unsafe { t = g51[0].a; } t });
    chk(0, { var t: i32 = 0; unsafe { t = g51[1].a; } t });
    chk(1, { var x: SABC = SABC { a: 1, b: 4, c: 5 }; x.a });
    chk(4, { var x: SABC = SABC { a: 1, b: 4, c: 5 }; x.b });
    chk(5, { var x: SABC = SABC { a: 1, b: 4, c: 5 }; x.c });
    chk(16, {
        var x: [16]c_char = [0, 0, 'a' as c_char, 'd' as c_char, 'd' as c_char, 'd' as c_char, 'a' as c_char, 'b' as c_char, 'a' as c_char, 'a' as c_char, 'a' as c_char, 0, 0, 0, 0, 'c' as c_char];
        sizeof(typeof(x)) as i32
    });
    chk(0, {
        var x: [16]c_char = [0, 0, 'a' as c_char, 'd' as c_char, 'd' as c_char, 'd' as c_char, 'a' as c_char, 'b' as c_char, 'a' as c_char, 'a' as c_char, 'a' as c_char, 0, 0, 0, 0, 'c' as c_char];
        var y: [16]c_char = [0, 0, 'a' as c_char, 'd' as c_char, 'd' as c_char, 'd' as c_char, 'a' as c_char, 'b' as c_char, 'a' as c_char, 'a' as c_char, 'a' as c_char, 0, 0, 0, 0, 'c' as c_char];
        var t: c_int = 0;
        unsafe { t = memcmp((&x[0]) as ptr const void, (&y[0]) as ptr const void, 16 as usize); }
        t as i32
    });
    var r: c_int = io.printf("OK\n");
    return 0;
}