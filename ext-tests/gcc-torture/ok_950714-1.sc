// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950714-1.c
// tags: portable c89 needs-libc
// c-note: The goto label is rewritten with a done flag and breaks.
// c-note: The C for loop variable i is visible after the loop, so it
// c-note: becomes an outer var i with while loops; the pointer loop
// c-note: over the var global array is a while loop whose body and
// c-note: pointer increment are inside unsafe. array is renamed
// c-note: array_g (a plain name would shadow nothing here, but the
// c-note: _g suffix marks the global).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var array_g: [10]i32 = [1, 1, 1, 1, 1, 1, 1, 1, 1, 1];
fn main() -> i32 {
    var i: i32 = 0;
    var done: bool = false;
    var pend: ptr i32 = null;
    unsafe {
        pend = (&array_g[9]) as ptr i32;
    }
    while (i < 10) {
        var p: ptr i32 = null;
        unsafe {
            p = (&array_g[0]) as ptr i32;
        }
        while (true) {
            if (p == pend) {
                break;
            }
            unsafe {
                if (*p == i) {
                    done = true;
                }
            }
            if (done) {
                break;
            }
            unsafe {
                p = p + 1;
            }
        }
        if (done) {
            break;
        }
        i += 1;
    }
    if (i != 1) {
        abort();
    }
    exit(0);
    return 0;
}
