// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr33142.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noinline attribute is dropped and volatile on the
// c-note: locals is dropped (no SafeC equivalent needed for check
// c-note: mode); abs is declared in an extern "C" block, and the long
// c-note: arguments are cast to c_int as in the C call.
extern "C" {
    fn abort() -> void;
    fn abs(j: c_int) -> c_int;
}
fn lisp_atan2(dy: c_long, dx: c_long) -> i32 {
    if (dx <= (0 as c_long)) {
        if (dy > (0 as c_long)) {
            if (abs(dx as c_int) <= abs(dy as c_int)) {
                return 1;
            }
            return 0;
        }
    }
    return 0;
}
fn main() -> i32 {
    var dy: c_long = 63 as c_long;
    var dx: c_long = -77 as c_long;
    if (lisp_atan2(dy, dx) != 0) {
        abort();
    }
    return 0;
}
