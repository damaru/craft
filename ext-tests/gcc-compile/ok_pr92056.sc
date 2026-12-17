// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr92056.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcmp/__builtin_sprintf become strcmp /
// c-note: sprintf from the cinclude headers. The GNU ?:
// c-note: omitted middle operand (b ?: "") is expanded with a
// c-note: local one-char array for the empty string. The byte
// c-note: pointer d is stepped inside unsafe; the loop exit
// c-note: (return) is sequenced before the increment, as in C.
use st = cinclude("string.h");
use io = cinclude("stdio.h");
var d: ptr const c_char = null;
fn foo(c: i32, e: ptr c_char, a: ptr const c_char, b: ptr const c_char) -> void {
    match (c) {
        33 => {
            var empty_arr: [1]c_char = [0 as c_char];
            var bp: ptr const c_char = null;
            if (b != null) {
                bp = b;
            } else {
                bp = (&empty_arr[0]) as ptr const c_char;
            }
            while (true) {
                var hit: bool = false;
                unsafe {
                    hit = st.strcmp(bp, d) != (0 as c_int);
                }
                if (hit) {
                    return;
                }
                unsafe {
                    d = d + 1;
                }
            }
        }
        4 => {
            io.sprintf(e, a);
        }
        default => { }
    }
}
