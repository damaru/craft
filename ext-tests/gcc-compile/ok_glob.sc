// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/glob.c
// tags: portable c89
// c-note: typedef int tt becomes a type alias. The var globals
// c-note: are incremented inside unsafe.

type tt = i32;
var a1: tt = 0;
var a2: tt = 0;
var a3: tt = 0;
fn foo() -> void {
    unsafe {
        a1 += 1;
        a2 += 1;
        a1 += 1;
    }
}
