// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/conversion.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: K&R parameter declarations are normalized to typed params.
// c-note: long double maps to f64 (the ld* functions). The __GNUC__
// c-note: long long sections are taken and the __HAVE_68881__ section
// c-note: takes its #else branch. The sizeof(double) >= 8 and
// c-note: sizeof(long double) >= 8 guards are dropped as true and their
// c-note: bodies kept. Large constants are built in locals from smaller
// c-note: literals: umax is 0U - 1, uhalf is umax / 2, uhigh is
// c-note: umax - uhalf (likewise ullmax/ullhalf/ullhigh), to avoid
// c-note: literals above i32 range.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn u2f(u: c_uint) -> f32 {
    return u as f32;
}
fn u2d(u: c_uint) -> f64 {
    return u as f64;
}
fn u2ld(u: c_uint) -> f64 {
    return u as f64;
}
fn s2f(s: i32) -> f32 {
    return s as f32;
}
fn s2d(s: i32) -> f64 {
    return s as f64;
}
fn s2ld(s: i32) -> f64 {
    return s as f64;
}
fn fnear(x: f32, y: f32) -> i32 {
    var t: f32 = x - y;
    if (t == 0.0 as f32 || x / t > 1000000.0 as f32) {
        return 1;
    }
    return 0;
}
fn dnear(x: f64, y: f64) -> i32 {
    var t: f64 = x - y;
    if (t == 0.0 || x / t > 100000000000000.0) {
        return 1;
    }
    return 0;
}
fn ldnear(x: f64, y: f64) -> i32 {
    var t: f64 = x - y;
    if (t == 0.0 || x / t > 1.0e32) {
        return 1;
    }
    return 0;
}
fn test_integer_to_float() -> void {
    var umax: c_uint = (0 as c_uint) - (1 as c_uint);
    var uhalf: c_uint = umax / (2 as c_uint);
    var uhigh: c_uint = umax - uhalf;
    if (u2f(0 as c_uint) != (0 as c_uint) as f32) { abort(); }
    if (fnear(u2f(umax), umax as f32) == 0) { abort(); }
    if (fnear(u2f(uhalf), uhalf as f32) == 0) { abort(); }
    if (u2f(uhigh) != uhigh as f32) { abort(); }
    if (u2d(0 as c_uint) != (0 as c_uint) as f64) { abort(); }
    if (dnear(u2d(umax), umax as f64) == 0) { abort(); }
    if (dnear(u2d(uhalf), uhalf as f64) == 0) { abort(); }
    if (u2d(uhigh) != uhigh as f64) { abort(); }
    if (u2ld(0 as c_uint) != (0 as c_uint) as f64) { abort(); }
    if (ldnear(u2ld(umax), umax as f64) == 0) { abort(); }
    if (ldnear(u2ld(uhalf), uhalf as f64) == 0) { abort(); }
    if (u2ld(uhigh) != uhigh as f64) { abort(); }
    if (s2f(0) != 0 as f32) { abort(); }
    if (fnear(s2f(-1), (-1) as f32) == 0) { abort(); }
    if (fnear(s2f(uhalf as i32), (uhalf as i32) as f32) == 0) { abort(); }
    if (s2f(uhigh as i32) != (uhigh as i32) as f32) { abort(); }
    if (s2d(0) != (0 as i32) as f64) { abort(); }
    if (dnear(s2d(-1), (-1) as f64) == 0) { abort(); }
    if (dnear(s2d(uhalf as i32), (uhalf as i32) as f64) == 0) { abort(); }
    if (s2d(uhigh as i32) != (uhigh as i32) as f64) { abort(); }
    if (s2ld(0) != (0 as i32) as f64) { abort(); }
    if (ldnear(s2ld(-1), (-1) as f64) == 0) { abort(); }
    if (ldnear(s2ld(uhalf as i32), (uhalf as i32) as f64) == 0) { abort(); }
    if (s2ld(uhigh as i32) != (uhigh as i32) as f64) { abort(); }
}
fn ull2f(u: c_ulonglong) -> f32 {
    return u as f32;
}
fn ull2d(u: c_ulonglong) -> f64 {
    return u as f64;
}
fn ull2ld(u: c_ulonglong) -> f64 {
    return u as f64;
}
fn sll2f(s: c_longlong) -> f32 {
    return s as f32;
}
fn sll2d(s: c_longlong) -> f64 {
    return s as f64;
}
fn sll2ld(s: c_longlong) -> f64 {
    return s as f64;
}
fn test_longlong_integer_to_float() -> void {
    var ullmax: c_ulonglong = (0 as c_ulonglong) - (1 as c_ulonglong);
    var ullhalf: c_ulonglong = ullmax / (2 as c_ulonglong);
    var ullhigh: c_ulonglong = ullmax - ullhalf;
    if (ull2f(0 as c_ulonglong) != (0 as c_ulonglong) as f32) { abort(); }
    if (ull2f(ullmax) != ullmax as f32) { abort(); }
    if (ull2f(ullhalf) != ullhalf as f32) { abort(); }
    if (ull2f(ullhigh) != ullhigh as f32) { abort(); }
    if (ull2d(0 as c_ulonglong) != (0 as c_ulonglong) as f64) { abort(); }
    if (ull2d(ullmax) != ullmax as f64) { abort(); }
    if (ull2d(ullhalf) != ullhalf as f64) { abort(); }
    if (ull2d(ullhigh) != ullhigh as f64) { abort(); }
    if (ull2ld(0 as c_ulonglong) != (0 as c_ulonglong) as f64) { abort(); }
    if (ull2ld(ullmax) != ullmax as f64) { abort(); }
    if (ull2ld(ullhalf) != ullhalf as f64) { abort(); }
    if (ull2ld(ullhigh) != ullhigh as f64) { abort(); }
    if (sll2f(0 as c_longlong) != (0 as c_longlong) as f32) { abort(); }
    if (sll2f(-1 as c_longlong) != (-1 as c_longlong) as f32) { abort(); }
    if (fnear(sll2f(ullhalf as c_longlong), (ullhalf as c_longlong) as f32) == 0) { abort(); }
    if (sll2f(ullhigh as c_longlong) != (ullhigh as c_longlong) as f32) { abort(); }
    if (sll2d(0 as c_longlong) != (0 as c_longlong) as f64) { abort(); }
    if (sll2d(-1 as c_longlong) != (-1 as c_longlong) as f64) { abort(); }
    if (dnear(sll2d(ullhalf as c_longlong), (ullhalf as c_longlong) as f64) == 0) { abort(); }
    if (dnear(sll2d(ullhigh as c_longlong), (ullhigh as c_longlong) as f64) == 0) { abort(); }
    if (sll2ld(0 as c_longlong) != (0 as c_longlong) as f64) { abort(); }
    if (sll2ld(-1 as c_longlong) != (-1 as c_longlong) as f64) { abort(); }
    if (ldnear(sll2ld(ullhalf as c_longlong), (ullhalf as c_longlong) as f64) == 0) { abort(); }
    if (ldnear(sll2ld(ullhigh as c_longlong), (ullhigh as c_longlong) as f64) == 0) { abort(); }
}
fn f2u(f: f32) -> c_uint {
    return f as c_uint;
}
fn d2u(d: f64) -> c_uint {
    return d as c_uint;
}
fn ld2u(d: f64) -> c_uint {
    return d as c_uint;
}
fn f2s(f: f32) -> i32 {
    return f as i32;
}
fn d2s(d: f64) -> i32 {
    return d as i32;
}
fn ld2s(d: f64) -> i32 {
    return d as i32;
}
fn test_float_to_integer() -> void {
    var umax: c_uint = (0 as c_uint) - (1 as c_uint);
    var uhalf: c_uint = umax / (2 as c_uint);
    var uhigh: c_uint = umax - uhalf;
    if (f2u(0.0 as f32) != (0 as c_uint)) { abort(); }
    if (f2u(0.999 as f32) != (0 as c_uint)) { abort(); }
    if (f2u(1.0 as f32) != (1 as c_uint)) { abort(); }
    if (f2u(1.99 as f32) != (1 as c_uint)) { abort(); }
    if (f2u(uhalf as f32) != uhalf && f2u(uhalf as f32) != uhalf + (1 as c_uint)) { abort(); }
    if (f2u(uhigh as f32) != uhigh) { abort(); }
    if (d2u(0.0) != (0 as c_uint)) { abort(); }
    if (d2u(0.999) != (0 as c_uint)) { abort(); }
    if (d2u(1.0) != (1 as c_uint)) { abort(); }
    if (d2u(1.99) != (1 as c_uint)) { abort(); }
    if (d2u(umax as f64) != umax) { abort(); }
    if (d2u(uhalf as f64) != uhalf) { abort(); }
    if (d2u(uhigh as f64) != uhigh) { abort(); }
    if (ld2u(0.0) != (0 as c_uint)) { abort(); }
    if (ld2u(0.999) != (0 as c_uint)) { abort(); }
    if (ld2u(1.0) != (1 as c_uint)) { abort(); }
    if (ld2u(1.99) != (1 as c_uint)) { abort(); }
    if (ld2u(umax as f64) != umax) { abort(); }
    if (ld2u(uhalf as f64) != uhalf) { abort(); }
    if (ld2u(uhigh as f64) != uhigh) { abort(); }
    if (f2s(0.0 as f32) != 0) { abort(); }
    if (f2s(0.999 as f32) != 0) { abort(); }
    if (f2s(1.0 as f32) != 1) { abort(); }
    if (f2s(1.99 as f32) != 1) { abort(); }
    if (f2s(-0.999 as f32) != 0) { abort(); }
    if (f2s(-1.0 as f32) != -1) { abort(); }
    if (f2s(-1.99 as f32) != -1) { abort(); }
    if (f2s((uhigh as i32) as f32) != (uhigh as i32)) { abort(); }
    if (d2s(0.0) != 0) { abort(); }
    if (d2s(0.999) != 0) { abort(); }
    if (d2s(1.0) != 1) { abort(); }
    if (d2s(1.99) != 1) { abort(); }
    if (d2s(-0.999) != 0) { abort(); }
    if (d2s(-1.0) != -1) { abort(); }
    if (d2s(-1.99) != -1) { abort(); }
    if (d2s(uhalf as f64) != (uhalf as i32)) { abort(); }
    if (d2s((uhigh as i32) as f64) != (uhigh as i32)) { abort(); }
    if (ld2s(0.0) != 0) { abort(); }
    if (ld2s(0.999) != 0) { abort(); }
    if (ld2s(1.0) != 1) { abort(); }
    if (ld2s(1.99) != 1) { abort(); }
    if (ld2s(-0.999) != 0) { abort(); }
    if (ld2s(-1.0) != -1) { abort(); }
    if (ld2s(-1.99) != -1) { abort(); }
    if (ld2s(uhalf as f64) != (uhalf as i32)) { abort(); }
    if (ld2s((uhigh as i32) as f64) != (uhigh as i32)) { abort(); }
}
fn f2ull(f: f32) -> c_ulonglong {
    return f as c_ulonglong;
}
fn d2ull(d: f64) -> c_ulonglong {
    return d as c_ulonglong;
}
fn ld2ull(d: f64) -> c_ulonglong {
    return d as c_ulonglong;
}
fn f2sll(f: f32) -> c_longlong {
    return f as c_longlong;
}
fn d2sll(d: f64) -> c_longlong {
    return d as c_longlong;
}
fn ld2sll(d: f64) -> c_longlong {
    return d as c_longlong;
}
fn test_float_to_longlong_integer() -> void {
    var ullmax: c_ulonglong = (0 as c_ulonglong) - (1 as c_ulonglong);
    var ullhalf: c_ulonglong = ullmax / (2 as c_ulonglong);
    var ullhigh: c_ulonglong = ullmax - ullhalf;
    if (f2ull(0.0 as f32) != (0 as c_ulonglong)) { abort(); }
    if (f2ull(0.999 as f32) != (0 as c_ulonglong)) { abort(); }
    if (f2ull(1.0 as f32) != (1 as c_ulonglong)) { abort(); }
    if (f2ull(1.99 as f32) != (1 as c_ulonglong)) { abort(); }
    if (f2ull(ullhalf as f32) != ullhalf && f2ull(ullhalf as f32) != ullhalf + (1 as c_ulonglong)) { abort(); }
    if (f2ull(ullhigh as f32) != ullhigh) { abort(); }
    if (d2ull(0.0) != (0 as c_ulonglong)) { abort(); }
    if (d2ull(0.999) != (0 as c_ulonglong)) { abort(); }
    if (d2ull(1.0) != (1 as c_ulonglong)) { abort(); }
    if (d2ull(1.99) != (1 as c_ulonglong)) { abort(); }
    if (d2ull(ullhalf as f64) != ullhalf && d2ull(ullhalf as f64) != ullhalf + (1 as c_ulonglong)) { abort(); }
    if (d2ull(ullhigh as f64) != ullhigh) { abort(); }
    if (ld2ull(0.0) != (0 as c_ulonglong)) { abort(); }
    if (ld2ull(0.999) != (0 as c_ulonglong)) { abort(); }
    if (ld2ull(1.0) != (1 as c_ulonglong)) { abort(); }
    if (ld2ull(1.99) != (1 as c_ulonglong)) { abort(); }
    if (ld2ull(ullhalf as f64) != ullhalf && ld2ull(ullhalf as f64) != ullhalf + (1 as c_ulonglong)) { abort(); }
    if (ld2ull(ullhigh as f64) != ullhigh) { abort(); }
    if (f2sll(0.0 as f32) != (0 as c_longlong)) { abort(); }
    if (f2sll(0.999 as f32) != (0 as c_longlong)) { abort(); }
    if (f2sll(1.0 as f32) != (1 as c_longlong)) { abort(); }
    if (f2sll(1.99 as f32) != (1 as c_longlong)) { abort(); }
    if (f2sll(-0.999 as f32) != (0 as c_longlong)) { abort(); }
    if (f2sll(-1.0 as f32) != (-1 as c_longlong)) { abort(); }
    if (f2sll(-1.99 as f32) != (-1 as c_longlong)) { abort(); }
    if (f2sll((ullhigh as c_longlong) as f32) != (ullhigh as c_longlong)) { abort(); }
    if (d2sll(0.0) != (0 as c_longlong)) { abort(); }
    if (d2sll(0.999) != (0 as c_longlong)) { abort(); }
    if (d2sll(1.0) != (1 as c_longlong)) { abort(); }
    if (d2sll(1.99) != (1 as c_longlong)) { abort(); }
    if (d2sll(-0.999) != (0 as c_longlong)) { abort(); }
    if (d2sll(-1.0) != ( -1 as c_longlong)) { abort(); }
    if (d2sll(-1.99) != (-1 as c_longlong)) { abort(); }
    if (d2sll(ullhalf as c_longlong as f64) != (ullhalf as c_longlong)) { abort(); }
    if (d2sll((ullhigh as c_longlong) as f64) != (ullhigh as c_longlong)) { abort(); }
    if (ld2sll(0.0) != (0 as c_longlong)) { abort(); }
    if (ld2sll(0.999) != (0 as c_longlong)) { abort(); }
    if (ld2sll(1.0) != (1 as c_longlong)) { abort(); }
    if (ld2sll(1.99) != (1 as c_longlong)) { abort(); }
    if (ld2sll(-0.999) != (0 as c_longlong)) { abort(); }
    if (ld2sll(-1.0) != (-1 as c_longlong)) { abort(); }
    if (ld2sll(-1.99) != (-1 as c_longlong)) { abort(); }
    if (ld2sll(ullhalf as c_longlong as f64) != (ullhalf as c_longlong)) { abort(); }
    if (ld2sll((ullhigh as c_longlong) as f64) != (ullhigh as c_longlong)) { abort(); }
}
fn main() -> i32 {
    test_integer_to_float();
    test_float_to_integer();
    test_longlong_integer_to_float();
    test_float_to_longlong_integer();
    exit(0);
    return 0;
}
