// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/statement-expression-1.c
// tags: portable c89 gcc-ext
// c-note: PR middle-end/30253 comment dropped. The GNU
// c-note: statement-expression macro f(x) is concretised to a
// c-note: plain fn (tmp is a local c_uint); __builtin_constant_p
// c-note: of a parameter is concretised to false, so the
// c-note: ternary is just f_g(x).
fn f_g(x: c_uint) -> c_uint {
    var tmp: c_uint = x;
    return tmp;
}
fn foo(x: c_uint) -> c_uint {
    return f_g(x);
}