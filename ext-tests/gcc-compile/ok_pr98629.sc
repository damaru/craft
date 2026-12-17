// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98629.c
// tags: portable c89
// c-note: the unsequenced compound assignments are sequenced:
// c-note: (a /= a |= b) first, then (*e += *e), then (c *= *e);
// c-note: the discarded result expression is kept as a statement.
var a: c_uint = 0;
var b: i32 = 0;
var c: i32 = 0;
fn foo() -> void {
    unsafe {
        var e: ptr c_uint = null;
        e = (&a) as ptr c_uint;
        a = a | (b as c_uint);
        a = a / a;
        *e = *e + *e;
        var t: i32 = c * (*e as i32);
        c = t;
        var u: i32 = ((0 as c_uint) <= *e) as i32;
        (a as i32) - u * t;
    }
}
