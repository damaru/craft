// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr100453.c
// tags: portable c89 needs-libc
// c-note: the 4-bit signed bit-field b is rewritten as a plain
// c-note: i32 field (only the zero value is ever stored, so the
// c-note: width truncation is not observable); struct a becomes
// c-note: A_s and the globals c/e/d become var globals in unsafe.
struct A_s {
    b: i32
}
var d_g: A_s = A_s { b: 0 };
var c_g: i32 = 0;
var e_g: i32 = 0;
const f_g: A_s = A_s { b: 0 };
fn g_fn(h: A_s) -> void {
    while (true) {
        var cv: i32 = 0;
        unsafe {
            cv = c_g;
        }
        if (!(cv < 1)) {
            break;
        }
        unsafe {
            d_g = h;
            c_g = c_g + 1;
        }
    }
    unsafe {
        e_g = h.b;
        c_g = h.b;
    }
}
fn main() -> i32 {
    g_fn(f_g);
    return 0;
}
