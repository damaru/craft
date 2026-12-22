// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr47157.c
// tags: portable c89 needs-cpp
// c-note: __INT_MAX__ is folded to 2147483647. bar/baz are extern "C".
// c-note: the function named test is renamed tst (reserved name).
// c-note: the empty for loop over the unsigned long global e is a
// c-note: while loop inside unsafe (e is a var global).
struct S {
    a: c_uint,
    b: c_uint
}
var c: S = S { a: 1, b: 0 };
var e: c_ulong = 0;
extern "C" {
    fn bar(x: i32) -> void;
    fn baz() -> i32;
}
fn foo(x: i32, y: c_short) -> i32 {
    var yi: i32 = y as i32;
    var lhs: i32 = x ^ yi;
    var terr: i32 = lhs & ~(2147483647);
    var inner: i32 = x ^ terr;
    var mid: i32 = (inner - yi) ^ yi;
    var res: i32 = lhs & mid;
    if (res < 0) {
        return x;
    } else {
        return x - yi;
    }
}
fn tst() -> void {
    var ab: c_uint = 0;
    unsafe {
        ab = c.a | c.b;
    }
    var yv: c_short = 0 - 1;
    var fv: i32 = if (baz() != (ab as i32)) { 1 } else { 0 };
    bar(foo(fv, yv));
    unsafe {
        e = 0 as c_ulong;
        while (e != (0 as c_ulong)) {
            e = 1 as c_ulong;
        }
    }
}
