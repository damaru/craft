// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/uabs-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins harness test translated standalone (main_test as a
// c-note: plain fn, no main invented); uabs/ulabs are extern "C"
// c-note: declarations (supplied by uabs-1-lib.c in the GCC harness)
// c-note: and abs_called is a var global read inside unsafe.
var abs_called: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn uabs(x: i32) -> c_uint;
    fn ulabs(x: c_long) -> c_ulong;
}
fn main_test() -> void {
    if (ulabs(0 as c_long) != (0 as c_ulong)) {
        abort();
    }
    if (uabs(0) != (0 as c_uint)) {
        abort();
    }
    unsafe {
        if (abs_called == 0) {
            abort();
        }
    }
}
