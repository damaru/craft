// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr31072.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the volatile qualifier is dropped and __builtin_abort is
// c-note: rewritten as abort. The var global is read in main inside
// c-note: an unsafe block.
extern "C" {
    fn abort() -> void;
}
var ReadyFlag_NotProperlyInitialized: i32 = 1;
fn main() -> i32 {
    unsafe {
        if (ReadyFlag_NotProperlyInitialized != 1) {
            abort();
        }
    }
    return 0;
}
