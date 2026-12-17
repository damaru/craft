// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53058.c
// tags: portable c89
// c-note: var-global accesses are inside unsafe.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
fn foo() -> void {
    unsafe {
        c = b >> 16;
        if (c > 32767) {
            c = 0;
        }
        a = b;
    }
}
