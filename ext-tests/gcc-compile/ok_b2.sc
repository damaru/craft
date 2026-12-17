// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/b2.c
// tags: portable c89
// c-note: the 8-bit bit-fields become plain c_uint fields with an
// c-note: explicit 8-bit mask on the store to b (the only assignment);
// c-note: no layout or sizeof dependence. Struct tag s is renamed s_s
// c-note: because tags and values share one namespace.
struct s_s {
    a: c_uint,
    b: c_uint,
    c: c_uint,
    d: c_uint
}
fn foo(sv: s_s, i: i32) -> s_s {
    var t: s_s = sv;
    t.b = (i as c_uint) & (255 as c_uint);
    return t;
}
