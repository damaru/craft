// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071219-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline, noclone)) is dropped; sizeof(x->s)
// c-note: and sizeof(a.s) are the concrete 25 of [25]c_char; memset
// c-note: comes from cinclude <string.h>; pointer field work and the
// c-note: global p accesses are inside unsafe.
use strs = cinclude("string.h");
struct S {
    s: [25]c_char,
}
var p: ptr S = null;
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr S, set: i32) -> void {
    unsafe {
        for (var i: i32 = 0; i < 25; i += 1) {
            if ((*x).s[i] != (0 as c_char)) {
                abort();
            } else {
                if (set != 0) {
                    (*x).s[i] = set as c_char;
                }
            }
        }
        p = x;
    }
}
fn test1() -> void {
    var a: S = S { s: [0 as c_char, ..] };
    unsafe {
        strs.memset((&a.s[0]) as ptr void, 0, sizeof([25]c_char));
    }
    foo((&a) as ptr S, 0);
    var b: S = a;
    foo((&b) as ptr S, 1);
    b = a;
    b = b;
    foo((&b) as ptr S, 0);
}
fn test2() -> void {
    var a: S = S { s: [0 as c_char, ..] };
    unsafe {
        strs.memset((&a.s[0]) as ptr void, 0, sizeof([25]c_char));
    }
    foo((&a) as ptr S, 0);
    var b: S = a;
    foo((&b) as ptr S, 1);
    b = a;
    unsafe {
        b = *p;
    }
    foo((&b) as ptr S, 0);
}
fn test3() -> void {
    var a: S = S { s: [0 as c_char, ..] };
    unsafe {
        strs.memset((&a.s[0]) as ptr void, 0, sizeof([25]c_char));
    }
    foo((&a) as ptr S, 0);
    var b: S = a;
    foo((&b) as ptr S, 1);
    unsafe {
        *p = a;
        *p = b;
    }
    foo((&b) as ptr S, 0);
}
fn main() -> i32 {
    test1();
    test2();
    test3();
    return 0;
}
