// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021113-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_alloca(sizeof(int)) becomes the address of a local i32
// c-note: slot; pointer dereferences are inside unsafe.
extern "C" {
    fn abort() diverges;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr i32) -> void {
    unsafe {
        *p = 10;
    }
}
fn main() -> i32 {
    var slot: i32 = 0;
    var ptr: ptr i32 = (&slot) as ptr i32;
    unsafe {
        *ptr = 5;
    }
    foo(ptr);
    unsafe {
        if (*ptr == 5) {
            abort();
        }
    }
    exit(0);
    return 0;
}
