// source: refs/tinycc/tests/tests2/33_ternary_op.c
// tags: portable c11 needs-libc gcc-ext
// run: 33_ternary_op.c:26: warning: pointer/integer mismatch in conditional expression
// run: 0
// run: 1
// run: 4
// run: 9
// run: 16
// run: 15
// run: 18
// run: 21
// run: 24
// run: 27
// run: 152
// run: okay
// run: 1
// c-note: fp is always f, so every (fp ? ... : ...)() call in
// c-note: call_fp collapses to f(); the _Generic selections are
// c-note: dropped. getme reads s when non-null (the executed path
// c-note: in the test). The yarpgen expression is sequenced with
// c-note: its ULL factor multiplied by ((LLONG_MIN) * 0) == 0, so
// c-note: the right side is 0. Large literals are composed (E313).
use io = cinclude("stdio.h");
extern "C" {
    fn abort() -> void;
}
struct condstruct { i: i32 }
struct stru { x: i32 }
struct stru2 { x: i32 }
var someglobal: i32 = 0;
var tf_4_var_2: c_ushort = 29886 as c_ushort;
const tf_4_var_34: c_ushort = 54077 as c_ushort;
const tf_4_var_86: c_ushort = 1129 as c_ushort;
var tf_4_var_98: c_long = 0 as c_long;
var tf_4_var_132: c_long = 0 as c_long;
var tf_4_array_8: [9]c_ushort = [52593 as c_ushort, 34626 as c_ushort, 28127 as c_ushort, 8124 as c_ushort, 11473 as c_ushort, 14634 as c_ushort, 8370 as c_ushort, 31153 as c_ushort, 31060 as c_ushort];
var tf_4_array_2: [6]c_ushort = [7493 as c_ushort, 64504 as c_ushort, 22566 as c_ushort, 54931 as c_ushort, 44752 as c_ushort, 18026 as c_ushort];
var tf_4_array_3: [9]c_ushort = [22671 as c_ushort, 46595 as c_ushort, 24007 as c_ushort, 22460 as c_ushort, 12020 as c_ushort, 19732 as c_ushort, 46148 as c_ushort, 3906 as c_ushort, 26139 as c_ushort];
var tf_4_array_7: [9]c_ushort = [24530 as c_ushort, 26236 as c_ushort, 61122 as c_ushort, 9019 as c_ushort, 26099 as c_ushort, 31028 as c_ushort, 1078 as c_ushort, 27042 as c_ushort, 36756 as c_ushort];
var tf_4_array_4: [9]c_ushort = [32711 as c_ushort, 2853 as c_ushort, 55531 as c_ushort, 52731 as c_ushort, 6621 as c_ushort, 38797 as c_ushort, 23543 as c_ushort, 64627 as c_ushort, 55640 as c_ushort];
fn f() -> void {
}
fn call_fp() -> void {
    f();
    f();
    f();
    f();
    f();
    f();
    f();
}
fn getme(s: ptr condstruct, i: i32) -> i32 {
    if (i == 9999) {
    }
    var v: i32 = 0;
    unsafe {
        if (s != null) {
            v = (*s).i;
        }
    }
    return v + v + v + v;
}
fn constantcond() -> void {
    var g: i32 = 0;
    unsafe {
        g = someglobal;
    }
    var t: i32 = if (g != 0) { 0 } else { 0 };
    var u: i32 = if (t != 0) { 8 } else { 9 };
    if (u != 0) {
        io.printf("okay\n");
    }
}
fn tst_yarpgen() -> void {
    var v98l: c_longlong = -4448775496354969734;
    var v2: i32 = 0;
    var v34: i32 = tf_4_var_34 as i32;
    var v86: i32 = tf_4_var_86 as i32;
    var a80: i32 = 0;
    var a20: i32 = 0;
    var a36: i32 = 0;
    var a37: i32 = 0;
    var a75: i32 = 0;
    var a71: i32 = 0;
    var a40: i32 = 0;
    unsafe {
        v2 = tf_4_var_2 as i32;
        tf_4_var_98 = v98l as c_long;
        a80 = tf_4_array_8[0] as i32;
        a20 = tf_4_array_2[0] as i32;
        a36 = tf_4_array_3[6] as i32;
        a37 = tf_4_array_3[7] as i32;
        a75 = tf_4_array_7[5] as i32;
        a71 = tf_4_array_7[1] as i32;
        a40 = tf_4_array_4[0] as i32;
    }
    var b1: bool = (v86 != 0) && (a80 != 0);
    var term1: i32 = if (b1) { ((v2 != 0) || (8 != 0)) as i32 } else { ((a20 != 0) || (0 - 4096 != 0)) as i32 };
    var b2: bool = ((a36 != 0) || (v34 != 0)) && ((a37 != 0) || (v98l != 0));
    var den_base: bool = ((65530 != 0) && (((a75 & a71) | (a40 & a40)) != 0));
    var den: i32 = (den_base) as i32;
    var modv: i32 = 0;
    if (den != 0) {
        modv = term1 % den;
    }
    var rhs: c_ulonglong = 0 as c_ulonglong;
    var result: c_long = 0 as c_long;
    if ((modv as c_ulonglong) <= rhs) {
        result = 1 as c_long;
    } else {
        result = 0 as c_long;
    }
    unsafe {
        tf_4_var_132 = result;
        io.printf("%ld\n", tf_4_var_132);
    }
}
fn main() -> i32 {
    var Count: i32 = 0;
    for (Count = 0; Count < 10; Count += 1) {
        var v: i32 = if (Count < 5) { Count * Count } else { Count * 3 };
        io.printf("%d\n", v);
    }
    var c0: i32 = 0;
    var astr: stru = stru { x: 'A' as i32 };
    var bstr: stru = stru { x: 'B' as i32 };
    var dstr: stru2 = stru2 { x: 'D' as i32 };
    if (dstr.x == 0) {
    }
    if (astr.x != ('A' as i32)) {
        abort();
    }
    if (astr.x != ('A' as i32)) {
        abort();
    }
    if (astr.x != ('A' as i32)) {
        abort();
    }
    if (astr.x != ('A' as i32)) {
        abort();
    }
    c0 = 1;
    if (astr.x != ('A' as i32)) {
        abort();
    }
    var fl0: f32 = 0.0 as f32;
    var db0: f64 = 0.0;
    if (sizeof(i32) != sizeof(typeof(c0))) {
        abort();
    }
    if (sizeof(f64) != sizeof(typeof(db0))) {
        abort();
    }
    if (sizeof(f64) != sizeof(typeof(db0))) {
        abort();
    }
    if (sizeof(f32) != sizeof(typeof(fl0))) {
        abort();
    }
    if (sizeof(f64) != sizeof(typeof(db0))) {
        abort();
    }
    var cs: condstruct = condstruct { i: 38 };
    io.printf("%d\n", getme((&cs) as ptr condstruct, 0));
    constantcond();
    tst_yarpgen();
    return 0;
}
