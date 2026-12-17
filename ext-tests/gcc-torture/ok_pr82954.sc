// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr82954.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noipa)) and restrict dropped; the asm volatile
// c-note: memory barrier in main is dropped; pointer parameters are
// c-note: copied to local pointers and indexed inside unsafe.
extern "C" {
    fn abort() -> void;
}
fn foo(p: ptr i32, q: ptr i32) -> void {
    var lp: ptr i32 = p;
    var lq: ptr i32 = q;
    unsafe {
        lp[0] = lp[0] ^ 1;
        lp[1] = lp[1] ^ 2;
        lp[2] = lp[2] ^ lq[2];
        lp[3] = lp[3] ^ lq[3];
    }
}
fn main() -> i32 {
    var p: [4]i32 = [16, 32, 64, 128];
    var q: [4]i32 = [8, 4, 2, 1];
    foo((&p[0]) as ptr i32, (&q[0]) as ptr i32);
    if (p[0] != 17 || p[1] != 34 || p[2] != 66 || p[3] != 129) {
        abort();
    }
    return 0;
}
