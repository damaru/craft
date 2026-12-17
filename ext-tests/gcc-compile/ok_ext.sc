// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/ext.c
// tags: portable c89 needs-cpp
// c-note: dg -std=gnu89 dropped. The #if __INT_MAX__ guard
// c-note: resolves to the else branch (INT_MAX is 2147483647 here),
// c-note: so the exit(0) main is dropped. The bit-fields are rewritten
// c-note: as plain c_uint fields: the layout/size is not observed by
// c-note: the test, which only reads b30 back out of the struct.
// c-note: K&R definition with implicit int return normalized.
// c-note: struct foo is renamed foo_s (it would collide with fn foo
// c-note: in the shared tag/value namespace).

struct foo_s {
    b31: c_uint,
    b30: c_uint,
    b29: c_uint,
    rest: c_uint
}
fn foo(a: foo_s) -> i32 {
    return a.b30 as i32;
}
