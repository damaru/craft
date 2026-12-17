// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79327.c
// tags: portable c89 needs-libc gcc-ext
// c-note: volatile on the global is dropped (no SafeC spelling); global
// c-note: accesses are in unsafe; __builtin_sprintf becomes a plain
// c-note: sprintf extern call; format literals become c_char arrays.
var a: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn sprintf(s: ptr c_char, fmt: ptr const c_char, ...) -> c_int;
}
fn main() -> i32 {
    var buf: [64]c_char = [0, ..];
    var fmto: [6]c_char = ['%' as c_char, '#' as c_char, 'h' as c_char, 'h' as c_char, 'o' as c_char, 0 as c_char];
    var fmtx: [6]c_char = ['%' as c_char, '#' as c_char, 'h' as c_char, 'h' as c_char, 'x' as c_char, 0 as c_char];
    unsafe {
        if (sprintf((&buf[0]) as ptr c_char, (&fmto[0]) as ptr const c_char, a) != 1) {
            abort();
        }
        if (sprintf((&buf[0]) as ptr c_char, (&fmtx[0]) as ptr const c_char, a) != 1) {
            abort();
        }
        a = 1;
        if (sprintf((&buf[0]) as ptr c_char, (&fmto[0]) as ptr const c_char, a) != 2) {
            abort();
        }
        if (sprintf((&buf[0]) as ptr c_char, (&fmtx[0]) as ptr const c_char, a) != 3) {
            abort();
        }
        a = 127;
        if (sprintf((&buf[0]) as ptr c_char, (&fmto[0]) as ptr const c_char, a) != 4) {
            abort();
        }
        if (sprintf((&buf[0]) as ptr c_char, (&fmtx[0]) as ptr const c_char, a) != 4) {
            abort();
        }
    }
    return 0;
}
