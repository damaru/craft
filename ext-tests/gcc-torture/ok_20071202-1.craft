// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071202-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) is dropped; the struct assignment
// c-note: *s = {...} goes through a temporary so the a/b reads happen
// c-note: before the store; the field work is inside unsafe.
struct T {
    t: i32,
    r: [8]i32,
}
struct S {
    a: i32,
    b: i32,
    c: [6]i32,
    d: T,
}
extern "C" {
    fn abort() -> void;
}
fn foo(s: ptr S) -> void {
    var pp: ptr S = s;
    unsafe {
        var tmp: S = S { a: (*pp).b, b: (*pp).a, c: [0, ..], d: (*pp).d };
        *pp = tmp;
    }
}
fn main() -> i32 {
    var s: S = S { a: 6, b: 12, c: [1, 2, 3, 4, 5, 6], d: T { t: 7, r: [8, 9, 10, 11, 12, 13, 14, 15] } };
    foo((&s) as ptr S);
    if (s.a != 12 || s.b != 6 || s.c[0] != 0 || s.c[1] != 0 || s.c[2] != 0 || s.c[3] != 0 || s.c[4] != 0 || s.c[5] != 0) {
        abort();
    }
    if (s.d.t != 7 || s.d.r[0] != 8 || s.d.r[1] != 9 || s.d.r[2] != 10 || s.d.r[3] != 11 || s.d.r[4] != 12 || s.d.r[5] != 13 || s.d.r[6] != 14 || s.d.r[7] != 15) {
        abort();
    }
    return 0;
}
