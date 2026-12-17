// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65053-2.c
// tags: portable c99 needs-libc gcc-ext
// c-note: globals i/x are renamed gi/gx; the whole main body is in
// c-note: unsafe; the empty asm barriers are dropped (no-op);
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
var gi: i32 = 0;
var gx: c_uint = 0;
fn main() -> i32 {
    unsafe {
        var n: c_uint = gx;
        var u: c_uint = 32 as c_uint;
        if ((n >= (32 as c_uint))) {
            abort();
        }
        if ((n != (0 as c_uint))) {
            u = n + (32 as c_uint);
        }
        while ((u != (32 as c_uint))) {
            u = 32 as c_uint;
            gi = 1;
        }
        if (gi != 0) {
            abort();
        }
    }
    return 0;
}
