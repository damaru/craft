// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bitf.c
// tags: portable c89 needs-cpp
// c-note: #define int unsigned makes the fields unsigned int, i.e.
// c-note: c_uint, and the implicit return type unsigned. The
// c-note: 1/9/16/6-bit bit-fields become plain c_uint fields (only
// c-note: d is read, compared to 0; no layout dependence). K&R
// c-note: definition normalised. Struct tag foo is renamed foo_s
// c-note: (tags and values share one namespace).
struct foo_s {
    aa: c_uint,
    a: c_uint,
    c: c_uint,
    d: c_uint
}
fn foo(a: foo_s, b: i32) -> c_uint {
    if (a.d == (0 as c_uint)) {
        return 1 as c_uint;
    }
    return 0 as c_uint;
}
