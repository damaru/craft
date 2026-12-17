// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr97421-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: noinline is dropped; the int *volatile c global is built in
// c-note: main inside unsafe. The b loop runs on a local mirror of
// c-note: the global (written back each outer iteration, as C does),
// c-note: and d/e/*c accesses are inside unsafe. The C fall-off-the-end
// c-note: of main becomes an explicit return 0.
var a_g: i32 = 0;
var b_g: i32 = 0;
var d_g: i32 = 0;
var e_g: i32 = 0;
var c_g: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn f_fn() -> void {
    for (var gi: i32 = 2; gi >= 0; gi -= 1) {
        unsafe {
            d_g = 0;
        }
        var bl: i32 = 0;
        while (bl <= 2) {
            bl += 1;
        }
        unsafe {
            b_g = bl;
            var cp: ptr i32 = c_g;
            e_g = *cp;
        }
    }
}
fn main() -> i32 {
    unsafe {
        c_g = (&a_g) as ptr i32;
    }
    f_fn();
    var bv: i32 = 0;
    unsafe {
        bv = b_g;
    }
    if (bv != 3) {
        abort();
    }
    return 0;
}
