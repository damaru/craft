// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bfins.c
// tags: portable c89
// c-note: K&R definition normalised. The 16-bit bit-fields become
// c-note: plain c_uint fields with an explicit 16-bit mask on the
// c-note: stores (no layout or sizeof dependence). Struct tag foo is
// c-note: renamed foo_s (tags and values share one namespace).
struct foo_s {
    j: c_uint,
    i: c_uint
}
fn foo(a: foo_s, b: i32) -> foo_s {
    var t: foo_s = a;
    t.j = (123 as c_uint) & (65535 as c_uint);
    t.i = (b as c_uint) & (65535 as c_uint);
    return t;
}
