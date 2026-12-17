// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960830-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: #ifdef __i386__ branch (inline asm mull) has no SafeC
// c-note: equivalent and is dropped; the non-i386 branch, a main
// c-note: that just exits 0, is kept (resolved by hand).
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    exit(0);
    return 0;
}
