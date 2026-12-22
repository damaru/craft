// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr39202.c
// tags: portable c89
// c-note: the anonymous structs become named structs t_a, t_b, t_c
// c-note: and u_s. The 1-bit field bbb becomes a plain c_uint field;
// c-note: its width is never observed (only whole-struct assignment).
union u_s {
    aaa: ptr i32
}
struct t_a {
    u: u_s
}
struct t_b {
    bbb: c_uint
}
struct t_c {
    ccc: i32,
    ddd: t_a,
    eee: t_b,
    fff: i32
}
struct t_d {
    f1: t_c,
    f2: t_c
}
fn foo() -> void {
    var ggg: t_d = t_d {};
    ggg.f1 = ggg.f2;
}
