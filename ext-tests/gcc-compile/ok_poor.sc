// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/poor.c
// tags: portable c89 gcc-ext
// c-note: the f0/f1/f2a/f2b prototypes have no definitions in the
// c-note: file and become extern "C" declarations (f0 and f1 are
// c-note: variadic, as declared). The void main(void) becomes
// c-note: fn main() -> i32 with return 0. Reads of the I, J and D
// c-note: globals and the s1 store are sequenced inside unsafe;
// c-note: the S parameters are renamed s_in.
struct s510 {
    c: [510]c_char
}
struct s511 {
    c: [511]c_char
}
extern "C" {
    fn f0(d: f64, ...) -> void;
    fn f1(d: f64, ...) -> s510;
    fn f2a(s_in: s510) -> void;
    fn f2b(s_in: s511) -> void;
}
var G510: s510 = s510 { c: [0, ..] };
var s1: s510 = s510 { c: [0, ..] };
var G511: s511 = s511 { c: [0, ..] };
var I: i32 = 0;
var J: i32 = 0;
var D: f64 = 0.0;
fn main() -> i32 {
    var dv: f64 = 0.0;
    var iv: i32 = 0;
    var jv: i32 = 0;
    unsafe {
        dv = D;
        iv = I;
        jv = J;
    }
    f0(dv, iv, jv);
    var tmp: s510 = s510 { c: [0, ..] };
    tmp = f1(dv, iv, dv);
    unsafe {
        s1 = tmp;
    }
    var g510v: s510 = s510 { c: [0, ..] };
    unsafe {
        g510v = G510;
    }
    f2a(g510v);
    var g511v: s511 = s511 { c: [0, ..] };
    unsafe {
        g511v = G511;
    }
    f2b(g511v);
    return 0;
}
