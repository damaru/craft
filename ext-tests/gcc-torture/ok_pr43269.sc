// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43269.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noinline/noclone attributes are dropped; var global accesses
// c-note: and the goto lbl_370 are inside unsafe. The label stays in
// c-note: its if (b) block as in C; jumping to it re-enters the for
// c-note: loop, which reinitializes g_261.
var g_21: i32 = 0;
var g_211: i32 = 0;
var g_261: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn func_32(b: i32) -> void {
    unsafe {
        if (b != 0) {
        lbl_370:
            g_21 = 1;
        }
        g_261 = -1;
        while (g_261 > -2) {
            if (g_211 + 1 != 0) {
                return;
            } else {
                g_21 = 1;
                goto lbl_370;
            }
            g_261 -= 1;
        }
    }
}
fn main() -> i32 {
    func_32(0);
    unsafe {
        if (g_261 != -1) {
            abort();
        }
    }
    return 0;
}
