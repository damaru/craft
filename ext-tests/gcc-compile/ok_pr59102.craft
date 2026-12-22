// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59102.c
// tags: portable c89
// c-note: accesses to the globals a, b, c, d, e and f are
// c-note: sequenced inside unsafe. The &&/|| chain is spelled
// c-note: with bool tests. The &e / *e store through the null
// c-note: pointer is kept inside unsafe, sequenced after the
// c-note: foo() call it stores (foo does not modify e).
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var f: i32 = 0;
struct S {
    f0: i32
}
var d: S = S { f0: 0 };
var e: ptr S = null;
fn foo() -> S {
    var t: bool = false;
    var bv: i32 = 0;
    var av: i32 = 0;
    var fv: i32 = 0;
    unsafe {
        bv = b;
        av = a;
        fv = f;
    }
    t = (bv != 0) || (av == 0) || ((fv % 11) != 0);
    unsafe {
        b = t as i32;
        c = t as i32;
    }
    var dv: S = S { f0: 0 };
    unsafe {
        dv = d;
    }
    return dv;
}
fn main() -> i32 {
    foo();
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    if (bv == 0) {
        var sv: S = foo();
        unsafe {
            var g: ptr ptr S = (&e) as ptr ptr S;
            *g = null;
            *e = sv;
        }
    }
    return 0;
}
