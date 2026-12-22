// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001027-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope initialiser p = &x is moved into main because
// c-note: borrowing the var global x requires unsafe there. Global x/p
// c-note: accesses and p[i] indexing are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
var x: i32 = 0;
var p: ptr i32 = null;
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        p = (&x) as ptr i32;
        x = 1;
        p[i] = 2;
        if (x != 2) {
            abort();
        }
    }
    exit(0);
    return 0;
}
