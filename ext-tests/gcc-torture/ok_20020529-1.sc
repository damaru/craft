// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020529-1.c
// tags: portable c89 needs-libc
// c-note: f1/f2 are defined before foo; foo's parameter d is copied to a
// c-note: mutable local; the switch becomes match; pointer field access
// c-note: is inside unsafe; static beenhere is a file-scope var and its
// c-note: post-increment is sequenced; struct self-pointer is assigned
// c-note: after declaration.
use libc = cinclude("stdlib.h");
struct Xx { a: i32, b: ptr Xx, c: c_short }
var beenhere: i32 = 0;
fn f1(p: ptr Xx) -> i32 {
    unsafe {
        var old: i32 = beenhere;
        beenhere = beenhere + 1;
        if (old > 1) {
            libc.abort();
        }
        return (beenhere > 1) as i32;
    }
}
fn f2() -> void {
    libc.abort();
}
fn foo(p: ptr Xx, b: i32, c: i32, d_arg: i32) -> i32 {
    var a: i32 = 0;
    var d: i32 = d_arg;
    unsafe {
        while (true) {
            a = f1(p);
            if (a != 0) {
                return 0;
            }
            if (b != 0) {
                continue;
            }
            (*p).c = d as c_short;
            if ((*p).a != 0) {
                f2();
            }
            if (c != 0) {
                f2();
            }
            d = (*p).c as i32;
            match (a) {
                1 => {
                    if ((*p).b != null) {
                        f2();
                    }
                    if (c != 0) {
                        f2();
                    }
                }
                default => { }
            }
        }
        return d;
    }
}
fn main() -> i32 {
    var s: Xx = Xx { a: 0, b: null, c: 23 as c_short };
    unsafe {
        s.b = (&s) as ptr Xx;
    }
    var r: i32 = foo((&s) as ptr Xx, 0, 0, 0);
    unsafe {
        if (r != 0 || s.a != 0 || s.b != (&s) as ptr Xx || s.c != 0 as c_short) {
            libc.abort();
        }
    }
    libc.exit(0);
    return 0;
}
