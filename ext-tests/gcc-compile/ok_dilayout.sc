// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dilayout.c
// tags: portable c89
// c-note: fn str is renamed str_fn (str is a primitive type name).
// c-note: Indexing and dereferencing through ptr are inside unsafe.
// c-note: struct foo is renamed foo_s (struct tags and values share
// c-note: one namespace, so it would collide with fn foo).

struct ii {
    a: i32,
    b: i32
}
struct foo_s {
    a: i32,
    ab: ii,
    b: i32
}
fn foo(p: ptr i32, a: foo_s) -> ii {
    unsafe {
        p[0 as usize] = a.a;
        p[1 as usize] = a.ab.a;
        p[2 as usize] = a.ab.b;
        p[3 as usize] = a.b;
    }
    return a.ab;
}
fn str_fn(ab: ii, p: ptr ii) -> void {
    unsafe {
        *p = ab;
    }
}
fn ll(ab: c_longlong, p: ptr c_longlong) -> void {
    unsafe {
        *p = ab;
    }
}
