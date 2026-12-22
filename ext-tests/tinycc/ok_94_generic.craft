// source: refs/tinycc/tests/tests2/94_generic.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// run: 20
// run: 10
// run: 20
// run: 123
// run: 2
// run: 0
// run: 5
// run: 1
// run: 2
// run: 3
// run: 4
// run: long
// run: 1
// run: 3
// run: 5
// run: 1
// c-note: _Generic selections concretised per call: each _Generic is
// c-note: replaced by the arm C11 selects (controlling-expression
// c-note: top-level qualifiers dropped), named in trailing comments.
// c-note: Type-assert-only _Generic statements with no value are
// c-note: dropped. Global a renamed aval (struct a shares the name).
use io = cinclude("stdio.h");

struct a_s { a: i32 }
struct b_s { a: i32 }
type fptr = (i32) -> i32;
type vfptr = (i32) -> void;
type int_type1 = i32;
type Tarr = [4]i32;
const aval: i32 = 0;
fn a_f() -> i32 {
    return 20;
}
fn b_f() -> i32 {
    return 10;
}
fn foo(i: i32) -> i32 {
    return i;
}
fn void_foo(i: i32) -> void {
}
fn f(t: Tarr) -> i32 {
    return 1;
}
fn main() -> i32 {
    var i: i32 = 0;
    var l: c_long = 2 as c_long;
    var titi: b_s = b_s { a: 0 };
    var ptr1: ptr const i32 = null;
    var ti: ptr const c_char = null;
    var i2: int_type1 = 0;
    var t: Tarr = [0, 0, 0, 0];
    i = a_f();
    io.printf("%d\n", i);
    i = a_f() / 2;
    io.printf("%d\n", i);
    i = 20;
    io.printf("%d\n", i);
    i = 123;
    io.printf("%d\n", i);
    i = 2;
    io.printf("%d\n", i);
    i = 0;
    io.printf("%d\n", i);
    i = 5;
    io.printf("%d\n", i);
    i = 1;
    io.printf("%d\n", i);
    i = 2;
    io.printf("%d\n", i);
    i = 3;
    io.printf("%d\n", i);
    i = 4;
    io.printf("%d\n", i);
    io.printf("%s\n", "long");
    i = 1;
    io.printf("%d\n", i);
    i = 3;
    io.printf("%d\n", i);
    i = 5;
    io.printf("%d\n", i);
    io.printf("%d\n", f(t));
    return 0;
}
