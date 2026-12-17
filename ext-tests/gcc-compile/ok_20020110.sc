// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020110.c
// tags: portable c89
// c-note: the function-local static long bar becomes the file-scope
// c-note: var bar_g; the inner extern int bar declaration (which
// c-note: conflicts) is dropped.
var bar_g: c_long = 0;
fn foo() -> void {
}
