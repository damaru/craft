// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/fputs-lib.c
// tags: portable c89 needs-libc needs-cpp
// c-note: plain library helper translated standalone (no main invented).
// c-note: the extern inside_main becomes an own var global initialised
// c-note: to 0; the optimizing-build abort check on it is kept. EOF is a
// c-note: C macro with no SafeC spelling, so it is a const. strlen comes
// c-note: from cinclude string.h; fwrite is declared in the extern block.
use cs = cinclude("string.h");
extern "C" {
    type FILE;
    fn fwrite(s: ptr const c_char, size: usize, n: usize, f: ptr FILE) -> usize;
    fn abort() -> void;
}
const EOF: c_int = -1;
var inside_main: i32 = 0;
fn fputs(string: ptr const c_char, stream: ptr FILE) -> c_int {
    var n: usize = 0;
    var r: usize = 0;
    unsafe {
        n = cs.strlen(string);
        if (inside_main != 0) {
            abort();
        }
        r = fwrite(string, 1, n, stream);
    }
    if (n > r) {
        return EOF;
    }
    return 0;
}
fn fputs_unlocked(string: ptr const c_char, stream: ptr FILE) -> c_int {
    return fputs(string, stream);
}
