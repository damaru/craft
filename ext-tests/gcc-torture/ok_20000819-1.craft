// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000819-1.c
// tags: portable c89 needs-libc
// c-note: a is a file-scope var array; sp is var because sp -= cnt updates it.
// c-note: pointer arithmetic, ordering and deref are inside unsafe; the
// c-note: pointer offset cnt is converted to usize.
var a: [2]i32 = [2, 0];
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn foo(var sp: ptr i32, cnt: i32) -> void {
    var p: ptr i32 = null;
    var top: ptr i32 = null;
    unsafe {
        top = sp;
        sp = sp - (cnt as usize);
        for (p = sp; p <= top; p = p + 1) {
            if (*p < 2) {
                exit(0);
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        foo((&a[1]) as ptr i32, 1);
    }
    abort();
    return 0;
}
