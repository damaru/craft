// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040823-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: memset takes sizeof(i32) for sizeof(warn); the noreturn
// c-note: attribute on bla is dropped, so main returns 0 after the call;
// c-note: dereferencing pwarn and assigning pwarn/warn are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn memset(d: ptr void, c: c_int, n: usize) -> ptr void;
}
var pwarn: ptr i32 = null;
fn bla() -> void {
    unsafe {
        if (*pwarn == 0) {
            abort();
        }
    }
    exit(0);
}
fn main() -> i32 {
    var warn: i32 = 0;
    unsafe {
        memset((&warn) as ptr void, 0 as c_int, sizeof(i32));
        pwarn = (&warn) as ptr i32;
        warn = 1;
    }
    bla();
    return 0;
}
