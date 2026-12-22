// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr22141-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: as pr22141-1, plus: the bare __attribute__((aligned)) on u, v
// c-note: and w is dropped (it carries no size argument and no alignment
// c-note: is observed by the test beyond the field writes).
// c-note: The noinline attributes are dropped and __builtin_abort
// c-note: becomes abort. The struct T nested inside struct S is flattened
// c-note: to an item-level struct. __builtin_memset(p, 0xaa, sizeof(*p))
// c-note: becomes stores of the byte 0xaa (-86 as c_char) to each c_char
// c-note: field. Field accesses through pointers go through copied
// c-note: pointers and whole-struct local copies inside unsafe; the
// c-note: file-scope var u and its field addresses are taken inside
// c-note: unsafe in main.

struct T { a: c_char, b: c_char, c: c_char, d: c_char }
struct S { t: T }
struct U { s: [4]S }
extern "C" {
    fn abort() -> void;
}
var u: S = S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } };
fn c1(p: ptr T) -> void {
    var pp: ptr T = p;
    var av: c_char = 0;
    var bv: c_char = 0;
    var cv: c_char = 0;
    var dv: c_char = 0;
    unsafe {
        av = (*pp).a;
        bv = (*pp).b;
        cv = (*pp).c;
        dv = (*pp).d;
    }
    if (av != (1 as c_char)) { abort(); }
    if (bv != (2 as c_char)) { abort(); }
    if (cv != (3 as c_char)) { abort(); }
    if (dv != (4 as c_char)) { abort(); }
    unsafe {
        (*pp).a = (-86 as c_char);
        (*pp).b = (-86 as c_char);
        (*pp).c = (-86 as c_char);
        (*pp).d = (-86 as c_char);
    }
}
fn c2(p: ptr S) -> void {
    var pp: ptr S = p;
    var sv: S = S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } };
    var tp: ptr T = null;
    unsafe {
        sv = *pp;
        tp = (&sv.t) as ptr T;
    }
    c1(tp);
    unsafe { *pp = sv; }
}
fn c3(p: ptr U) -> void {
    var pp: ptr U = p;
    var sv: U = U { s: [S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } }, ..] };
    var sp: ptr S = null;
    unsafe {
        sv = *pp;
        sp = (&sv.s[2]) as ptr S;
    }
    c2(sp);
    unsafe { *pp = sv; }
}
fn f1() -> void {
    unsafe {
        u = S { t: T { a: 1 as c_char, b: 2 as c_char, c: 3 as c_char, d: 4 as c_char } };
    }
}
fn f2() -> void {
    unsafe {
        u.t.a = 1 as c_char;
        u.t.b = 2 as c_char;
        u.t.c = 3 as c_char;
        u.t.d = 4 as c_char;
    }
}
fn f3() -> void {
    unsafe {
        u.t.d = 4 as c_char;
        u.t.b = 2 as c_char;
        u.t.a = 1 as c_char;
        u.t.c = 3 as c_char;
    }
}
fn f4() -> void {
    var v: S = S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } };
    v.t.a = 1 as c_char;
    v.t.b = 2 as c_char;
    v.t.c = 3 as c_char;
    v.t.d = 4 as c_char;
    c2((&v) as ptr S);
}
fn f5(p: ptr S) -> void {
    var pp: ptr S = p;
    unsafe {
        (*pp).t.a = 1 as c_char;
        (*pp).t.c = 3 as c_char;
        (*pp).t.d = 4 as c_char;
        (*pp).t.b = 2 as c_char;
    }
}
fn f6() -> void {
    var v: U = U { s: [S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } }, ..] };
    v.s[2].t.a = 1 as c_char;
    v.s[2].t.b = 2 as c_char;
    v.s[2].t.c = 3 as c_char;
    v.s[2].t.d = 4 as c_char;
    c3((&v) as ptr U);
}
fn f7(p: ptr U) -> void {
    var pp: ptr U = p;
    unsafe {
        (*pp).s[2].t.a = 1 as c_char;
        (*pp).s[2].t.c = 3 as c_char;
        (*pp).s[2].t.d = 4 as c_char;
        (*pp).s[2].t.b = 2 as c_char;
    }
}
fn main() -> i32 {
    var w: U = U { s: [S { t: T { a: 0 as c_char, b: 0 as c_char, c: 0 as c_char, d: 0 as c_char } }, ..] };
    var up: ptr S = null;
    var utp: ptr T = null;
    unsafe {
        up = (&u) as ptr S;
        utp = (&u.t) as ptr T;
    }
    f1();
    c2(up);
    f2();
    c1(utp);
    f3();
    c2(up);
    f4();
    f5(up);
    c2(up);
    f6();
    f7((&w) as ptr U);
    c3((&w) as ptr U);
    return 0;
}
