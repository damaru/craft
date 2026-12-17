// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20190228-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: var global a accesses are in unsafe; a && 1 is written as a
// c-note: bool-to-i32 conversion; __builtin_abort becomes abort().
var a: i32 = 1;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    unsafe {
        a = ~(((a != 0) && (1 != 0)) as i32);
        if (a < -1) {
            a = ~a;
        }
        if (a == 0) {
            abort();
        }
    }
    return 0;
}
