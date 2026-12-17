// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/20010124-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: harness test translated standalone (main_test, no main). Anonymous
// c-note: nested structs are named U_a/U_b. The prototypes of f and g become
// c-note: bodiless extern "C" declarations. u.b.s = f(&u.a.s) is written with
// c-note: union field accesses and address casts inside unsafe; u is
// c-note: zero-initialised with a union/struct literal.
struct S {
    stuff: [1024]c_char,
}
struct U_a {
    space: i32,
    s: S,
}
struct U_b {
    s: S,
    space: i32,
}
union U {
    a: U_a,
    b: U_b,
}
extern "C" {
    fn abort() -> void;
    fn f(p: ptr S) -> S;
    fn g(p: ptr U) -> void;
}
fn main_test() -> void {
    var u: U = U { a: U_a { space: 0, s: S { stuff: [0, ..] } } };
    unsafe {
        u.b.s = f((&(u.a.s)) as ptr S);
        u.a.s = f((&(u.b.s)) as ptr S);
        g((&u) as ptr U);
    }
}
