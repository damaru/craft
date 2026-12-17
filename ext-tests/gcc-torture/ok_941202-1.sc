// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/941202-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: static inline is dropped. alloca(sizeof(i)) has no SafeC
// c-note: equivalent; the storage is a plain local i32 and tmp points
// c-note: at it, which is all g(*tmp, 0) observes.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(x: i32, y: i32) -> void {
    var _y: i32 = y;
    if (x != 3) {
        abort();
    }
}
fn f(i: i32) -> void {
    var tmp_val: i32 = i;
    var tmp: ptr i32 = (&tmp_val) as ptr i32;
    unsafe {
        *tmp = i;
        g(*tmp, 0);
    }
}
fn main() -> i32 {
    f(3);
    exit(0);
    return 0;
}
