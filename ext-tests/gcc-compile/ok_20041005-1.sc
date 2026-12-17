// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20041005-1.c
// tags: portable c89
// c-note: the extern int x declaration inside f is dropped (it
// c-note: declared the same file-scope x); static becomes a plain
// c-note: file-scope var.
var x: i32 = 1;
fn f() -> void { }
