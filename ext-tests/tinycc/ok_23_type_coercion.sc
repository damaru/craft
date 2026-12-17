// source: refs/tinycc/tests/tests2/23_type_coercion.c
// tags: portable c89 needs-libc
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
// c-note: every C implicit conversion is an explicit as cast.
use io = cinclude("stdio.h");
fn charfunc(a: c_char) -> void {
    io.printf("char: %c\n", a as i32);
}
fn intfunc(a: i32) -> void {
    io.printf("int: %d\n", a);
}
fn floatfunc(a: f32) -> void {
    io.printf("float: %f\n", a);
}
fn main() -> i32 {
    charfunc('a' as c_char);
    charfunc(98 as c_char);
    charfunc((99.0 as i32) as c_char);
    intfunc('a' as i32);
    intfunc(98);
    intfunc(99.0 as i32);
    floatfunc(('a' as i32) as f32);
    floatfunc(98 as f32);
    floatfunc(99.0 as f32);
    var b: c_char = 97 as c_char;
    var c: c_char = (99.0 as i32) as c_char;
    io.printf("%d %d\n", b as i32, c as i32);
    var d: i32 = 'a' as i32;
    var e: i32 = 99.0 as i32;
    io.printf("%d %d\n", d, e);
    var f: f32 = ('a' as i32) as f32;
    var g: f32 = 97 as f32;
    io.printf("%f %f\n", f, g);
    return 0;
}
