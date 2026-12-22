// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr59386.c
// tags: portable c89
// c-note: accesses to the globals b and c are sequenced inside
// c-note: unsafe. foo falls off the end in C when the while arm
// c-note: is taken; a return of a zero struct is added. The
// c-note: uninitialised d is zero-initialised.
struct S {
    s: i32
}
struct T {
    t: i32,
    u: S
}
var c: T = T { t: 0, u: S { s: 0 } };
var b: i32 = 0;
fn foo() -> S {
    var bv: i32 = 0;
    unsafe {
        bv = b;
    }
    if (bv != 0) {
        var cv: i32 = 0;
        unsafe {
            cv = c.t;
        }
        while (cv != 0) {
            unsafe {
                cv = c.t;
            }
        }
    } else {
        var d: T = T { t: 0, u: S { s: 0 } };
        return d.u;
    }
    return S { s: 0 };
}
fn bar() -> S {
    var a: T = T { t: 0, u: S { s: 0 } };
    a.u = foo();
    return a.u;
}
