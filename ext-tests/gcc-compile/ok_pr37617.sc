// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37617.c
// tags: portable c89
// c-note: the string field of the union is renamed strp; union
// c-note: member writes and reads are inside unsafe.
union yystype { strp: ptr c_char, dval: f64, fval: f32 }
fn f() -> ptr c_char {
    var tok: yystype = yystype {};
    unsafe { tok.dval = 0.0; }
    unsafe { return tok.strp; }
}
fn f1() -> ptr c_char {
    var tok: yystype = yystype {};
    unsafe { tok.fval = 0.0; }
    unsafe { return tok.strp; }
}
