// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr44202-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __noreturn__/__noinline__ attributes are dropped; *b writes
// c-note: go through a local copy of the pointer parameter; the
// c-note: || chain in main is split into sequential checks (each
// c-note: aborts) so the call/short-circuit order is kept.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn add512(a: i32, b: ptr i32) -> i32 {
    var bp: ptr i32 = b;
    var c: i32 = a + 512;
    if (c != 0) {
        unsafe {
            *bp = a;
        }
    }
    return c;
}
fn add513(a: i32, b: ptr i32) -> i32 {
    var bp: ptr i32 = b;
    var c: i32 = a + 513;
    if (c == 0) {
        unsafe {
            *bp = a;
        }
    }
    return c;
}
fn main() -> i32 {
    var b0: i32 = -1;
    var b1: i32 = -1;
    if (add512(-512, (&b0) as ptr i32) != 0) {
        abort();
    }
    if (b0 != -1) {
        abort();
    }
    if (add513(-513, (&b1) as ptr i32) != 0) {
        abort();
    }
    if (b1 != -513) {
        abort();
    }
    exit(0);
    return 0;
}
