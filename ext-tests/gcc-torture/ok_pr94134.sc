// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr94134.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile is dropped (single-threaded observable behaviour is
// c-note: identical); global accesses are inside unsafe.
var a_g: i32 = 0;
var b_g: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        a_g += 1;
        b_g += 1;
    }
    var av: i32 = 0;
    var bv: i32 = 0;
    unsafe {
        av = a_g;
        bv = b_g;
    }
    if (av != 1 || bv != 2) {
        abort();
    }
    return 0;
}
