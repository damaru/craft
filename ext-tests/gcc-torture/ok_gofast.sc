// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/gofast.c
// tags: portable c89 needs-libc
// c-note: Integer-to-float and float-to-int conversions in the helpers and
// c-note: the int-returning comparison helpers are made explicit (as casts
// c-note: and sequenced 0/1 returns). fail returns 0 (the C fall-off-the-end
// c-note: value is unused) and takes its message as str so callers can pass
// c-note: literals; stderr is a null-initialised ptr FILE global read inside
// c-note: unsafe, and fail_count accesses are in unsafe.
extern "C" {
    type FILE;
    fn fprintf(f: ptr FILE, fmt: ptr const c_char, ...) -> c_int;
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var stderr: ptr FILE = null;
var fail_count: i32 = 0;
fn fp_add(a: f32, b: f32) -> f32 {
    var r: f32 = a + b;
    return r;
}
fn fp_sub(a: f32, b: f32) -> f32 {
    var r: f32 = a - b;
    return r;
}
fn fp_mul(a: f32, b: f32) -> f32 {
    var r: f32 = a * b;
    return r;
}
fn fp_div(a: f32, b: f32) -> f32 {
    var r: f32 = a / b;
    return r;
}
fn fp_neg(a: f32) -> f32 {
    var r: f32 = -a;
    return r;
}
fn dp_add(a: f64, b: f64) -> f64 {
    var r: f64 = a + b;
    return r;
}
fn dp_sub(a: f64, b: f64) -> f64 {
    var r: f64 = a - b;
    return r;
}
fn dp_mul(a: f64, b: f64) -> f64 {
    var r: f64 = a * b;
    return r;
}
fn dp_div(a: f64, b: f64) -> f64 {
    var r: f64 = a / b;
    return r;
}
fn dp_neg(a: f64) -> f64 {
    var r: f64 = -a;
    return r;
}
fn fp_to_dp(f: f32) -> f64 {
    var r: f64 = f as f64;
    return r;
}
fn dp_to_fp(d: f64) -> f32 {
    var r: f32 = d as f32;
    return r;
}
fn eqsf2(a: f32, b: f32) -> i32 {
    if (a == b) {
        return 1;
    }
    return 0;
}
fn nesf2(a: f32, b: f32) -> i32 {
    if (a != b) {
        return 1;
    }
    return 0;
}
fn gtsf2(a: f32, b: f32) -> i32 {
    if (a > b) {
        return 1;
    }
    return 0;
}
fn gesf2(a: f32, b: f32) -> i32 {
    if (a >= b) {
        return 1;
    }
    return 0;
}
fn ltsf2(a: f32, b: f32) -> i32 {
    if (a < b) {
        return 1;
    }
    return 0;
}
fn lesf2(a: f32, b: f32) -> i32 {
    if (a <= b) {
        return 1;
    }
    return 0;
}
fn eqdf2(a: f64, b: f64) -> i32 {
    if (a == b) {
        return 1;
    }
    return 0;
}
fn nedf2(a: f64, b: f64) -> i32 {
    if (a != b) {
        return 1;
    }
    return 0;
}
fn gtdf2(a: f64, b: f64) -> i32 {
    if (a > b) {
        return 1;
    }
    return 0;
}
fn gedf2(a: f64, b: f64) -> i32 {
    if (a >= b) {
        return 1;
    }
    return 0;
}
fn ltdf2(a: f64, b: f64) -> i32 {
    if (a < b) {
        return 1;
    }
    return 0;
}
fn ledf2(a: f64, b: f64) -> i32 {
    if (a <= b) {
        return 1;
    }
    return 0;
}
fn floatsisf(i: i32) -> f32 {
    var r: f32 = i as f32;
    return r;
}
fn floatsidf(i: i32) -> f64 {
    var r: f64 = i as f64;
    return r;
}
fn fixsfsi(f: f32) -> i32 {
    var r: i32 = f as i32;
    return r;
}
fn fixdfsi(d: f64) -> i32 {
    var r: i32 = d as i32;
    return r;
}
fn fixunssfsi(f: f32) -> c_uint {
    var r: c_uint = f as c_uint;
    return r;
}
fn fixunsdfsi(d: f64) -> c_uint {
    var r: c_uint = d as c_uint;
    return r;
}
fn fail(msg: str) -> i32 {
    unsafe {
        fail_count = fail_count + 1;
    }
    var r: c_int = 0;
    unsafe {
        r = fprintf(stderr, "Test failed: %s\n", raw_ptr(msg) as ptr const c_char);
    }
    return 0;
}
fn main() -> i32 {
    if (fp_add(1.0 as f32, 1.0 as f32) != 2.0 as f32) {
        var fr: i32 = fail("fp_add 1+1");
    }
    if (fp_sub(3.0 as f32, 2.0 as f32) != 1.0 as f32) {
        var fr: i32 = fail("fp_sub 3-2");
    }
    if (fp_mul(2.0 as f32, 3.0 as f32) != 6.0 as f32) {
        var fr: i32 = fail("fp_mul 2*3");
    }
    if (fp_div(3.0 as f32, 2.0 as f32) != 1.5 as f32) {
        var fr: i32 = fail("fp_div 3/2");
    }
    if (fp_neg(1.0 as f32) != -1.0 as f32) {
        var fr: i32 = fail("fp_neg 1");
    }
    if (dp_add(1.0, 1.0) != 2.0) {
        var fr: i32 = fail("dp_add 1+1");
    }
    if (dp_sub(3.0, 2.0) != 1.0) {
        var fr: i32 = fail("dp_sub 3-2");
    }
    if (dp_mul(2.0, 3.0) != 6.0) {
        var fr: i32 = fail("dp_mul 2*3");
    }
    if (dp_div(3.0, 2.0) != 1.5) {
        var fr: i32 = fail("dp_div 3/2");
    }
    if (dp_neg(1.0) != -1.0) {
        var fr: i32 = fail("dp_neg 1");
    }
    if (fp_to_dp(1.5 as f32) != 1.5) {
        var fr: i32 = fail("fp_to_dp 1.5");
    }
    if (dp_to_fp(1.5) != 1.5 as f32) {
        var fr: i32 = fail("dp_to_fp 1.5");
    }
    if (floatsisf(1) != 1.0 as f32) {
        var fr: i32 = fail("floatsisf 1");
    }
    if (floatsidf(1) != 1.0) {
        var fr: i32 = fail("floatsidf 1");
    }
    if (fixsfsi(1.42 as f32) != 1) {
        var fr: i32 = fail("fixsfsi 1.42");
    }
    if (fixunssfsi(1.42 as f32) != 1) {
        var fr: i32 = fail("fixunssfsi 1.42");
    }
    if (fixdfsi(1.42) != 1) {
        var fr: i32 = fail("fixdfsi 1.42");
    }
    if (fixunsdfsi(1.42) != 1) {
        var fr: i32 = fail("fixunsdfsi 1.42");
    }
    if (eqsf2(1.0 as f32, 1.0 as f32) == 0) {
        var fr: i32 = fail("eqsf2 1==1");
    }
    if (eqsf2(1.0 as f32, 2.0 as f32) != 0) {
        var fr: i32 = fail("eqsf2 1==2");
    }
    if (nesf2(1.0 as f32, 2.0 as f32) == 0) {
        var fr: i32 = fail("nesf2 1!=1");
    }
    if (nesf2(1.0 as f32, 1.0 as f32) != 0) {
        var fr: i32 = fail("nesf2 1!=1");
    }
    if (gtsf2(2.0 as f32, 1.0 as f32) == 0) {
        var fr: i32 = fail("gtsf2 2>1");
    }
    if (gtsf2(1.0 as f32, 1.0 as f32) != 0) {
        var fr: i32 = fail("gtsf2 1>1");
    }
    if (gtsf2(0.0 as f32, 1.0 as f32) != 0) {
        var fr: i32 = fail("gtsf2 0>1");
    }
    if (gesf2(2.0 as f32, 1.0 as f32) == 0) {
        var fr: i32 = fail("gesf2 2>=1");
    }
    if (gesf2(1.0 as f32, 1.0 as f32) == 0) {
        var fr: i32 = fail("gesf2 1>=1");
    }
    if (gesf2(0.0 as f32, 1.0 as f32) != 0) {
        var fr: i32 = fail("gesf2 0>=1");
    }
    if (ltsf2(1.0 as f32, 2.0 as f32) == 0) {
        var fr: i32 = fail("ltsf2 1<2");
    }
    if (ltsf2(1.0 as f32, 1.0 as f32) != 0) {
        var fr: i32 = fail("ltsf2 1<1");
    }
    if (ltsf2(1.0 as f32, 0.0 as f32) != 0) {
        var fr: i32 = fail("ltsf2 1<0");
    }
    if (lesf2(1.0 as f32, 2.0 as f32) == 0) {
        var fr: i32 = fail("lesf2 1<=2");
    }
    if (lesf2(1.0 as f32, 1.0 as f32) == 0) {
        var fr: i32 = fail("lesf2 1<=1");
    }
    if (lesf2(1.0 as f32, 0.0 as f32) != 0) {
        var fr: i32 = fail("lesf2 1<=0");
    }
    var fc: i32 = 0;
    unsafe {
        fc = fail_count;
    }
    if (fc != 0) {
        abort();
    }
    exit(0);
    return 0;
}
