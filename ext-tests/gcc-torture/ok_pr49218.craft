// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49218.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: the __SIZEOF_INT128__ branch is resolved by hand to the
// c-note: c_longlong typedef (the values here, 0 to 11, fit either
// c-note: spelling); float f is a zero var global (float item const
// c-note: is E603); the empty asm ("") is dropped; do-while becomes
// c-note: while true with a break at i == 11.
var f: f32 = 0.0;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    var i: c_longlong = 0;
    unsafe {
        i = f as c_longlong;
    }
    if (i <= 10) {
        while (true) {
            i += 1;
            if (i == 11) {
                break;
            }
        }
    }
    return 0;
}
