// source: refs/c-testsuite/tests/single-exec/00175.c
// tags: portable c89 needs-libc needs-cpp
// review: fixed charfunc/intfunc printed the float format instead of %c/%d
// run: char: a
// run: char: b
// run: char: c
// run: int: 97
// run: int: 98
// run: int: 99
// run: float: 97.000000
// run: float: 98.000000
// run: float: 99.000000
// run: 97 97
// run: 97 97
// run: 97.000000 97.000000
// c-note: an untyped literal cannot be cast (E314 on the literal type), so
// each conversion goes through a typed variable: an integer literal in an
// integer position defaults as in C, a float literal in a float position
// defaults to f32, and the mixed conversions (99.0 to char, 97.0 to char
// and int, 98 to float) step through a typed f32/f64 variable and an as;
// 'a' goes to int first because char is not an integer type for as; the
// float values are promoted to f64 for the variadic printf
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
fn charfunc(a: c_char) -> void { unsafe {
    var r: c_int = printf("char: %c\n", a as i32);
} }
fn intfunc(a: i32) -> void { unsafe {
    var r: c_int = printf("int: %d\n", a);
} }
fn floatfunc(a: f32) -> void { unsafe {
    var r: c_int = printf("float: %f\n", a as f64);
} }
fn main() -> i32 { unsafe {
    charfunc('a' as c_char);
    charfunc(98);
    var f99: f32 = 99.0;
    charfunc(f99 as c_char);
    intfunc('a' as i32);
    intfunc(98);
    intfunc(f99 as i32);
    floatfunc(('a' as i32) as f32);
    var n98: i32 = 98;
    floatfunc(n98 as f32);
    floatfunc(99.0);
    var b: c_char = 97;
    var fc: f32 = 97.0;
    var c: c_char = fc as c_char;
    var r1: c_int = printf("%d %d\n", b as i32, c as i32);
    var d: i32 = 'a' as i32;
    var fe: f64 = 97.0;
    var e: i32 = fe as i32;
    var r2: c_int = printf("%d %d\n", d, e);
    var f: f32 = ('a' as i32) as f32;
    var n97: i32 = 97;
    var g: f32 = n97 as f32;
    var r3: c_int = printf("%f %f\n", f as f64, g as f64);
    return 0;
} }
