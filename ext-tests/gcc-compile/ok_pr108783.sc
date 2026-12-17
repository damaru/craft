// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr108783.c
// tags: portable c89 gcc-ext
// c-note: the returns_twice attribute is dropped; the baz
// c-note: prototype becomes an extern "C" declaration. Integer
// c-note: logical expressions are spelled with != 0 tests and
// c-note: converted back with as i32.
extern "C" {
    fn baz(x: i32, y: i32) -> i32;
}
fn bar(x: i32) -> i32 {
    return x;
}
fn foo(x: i32, y: i32) -> i32 {
    var a: i32 = bar(x);
    var bz: i32 = baz(x, y);
    var t: bool = (y != 0) && (a != 0) && (a != 0);
    return t as i32;
}
fn qux(x: i32, y: i32) -> i32 {
    var a: i32 = bar(x);
    var bz: i32 = baz(x, y);
    var t: bool = (y != 0) && (a != 42) && (a >= 42);
    return t as i32;
}
fn corge(x: i32, y: i32) -> i32 {
    var a: i32 = bar(x);
    var bz: i32 = baz(x, y);
    var t: bool = (y != 0) || (a == 42) || (a > 42);
    return t as i32;
}
