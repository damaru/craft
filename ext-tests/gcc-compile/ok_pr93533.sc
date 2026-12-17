// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93533.c
// tags: portable c89
// c-note: operator precedence is made explicit with
// c-note: parentheses; every operation stays in c_ushort.
fn foo(var a: c_ushort) -> c_ushort {
    a = a - ((a >> (1 as c_ushort)) & (21845 as c_ushort));
    a = (a & (13107 as c_ushort)) + ((a >> (2 as c_ushort)) & (13107 as c_ushort));
    var t: c_ushort = (((a + (a >> (4 as c_ushort))) & (3855 as c_ushort)) * (257 as c_ushort));
    return t >> (8 as c_ushort);
}
