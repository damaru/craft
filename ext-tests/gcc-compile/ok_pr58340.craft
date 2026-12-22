// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr58340.c
// tags: portable c89
// c-note: accesses to the globals a, b, c and d are sequenced
// c-note: inside unsafe. The y == 0 and && 1 integer-valued
// c-note: logicals become bool tests cast back to i32. The foo
// c-note: ternary becomes an if.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
fn foo(x: i32, y: i32) -> i32 {
    if (y == 0) {
        return x;
    }
    return 1 % y;
}
fn main() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var t: bool = (av != 0);
    unsafe {
        c = t as i32;
    }
    while (true) {
        var dv: i32 = 0;
        var cv: i32 = 0;
        unsafe {
            dv = d;
            cv = c;
        }
        var r: i32 = foo(dv, cv);
        var t2: bool = (r != 0) && true;
        unsafe {
            b = t2 as i32;
        }
    }
    return 0;
}
