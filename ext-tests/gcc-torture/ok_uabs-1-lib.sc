// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/uabs-1-lib.c
// tags: portable c89 needs-libc gcc-ext
// c-note: harness library translated standalone (no main invented).
// c-note: the extern inside_main/abs_called globals become var globals
// c-note: read/written inside unsafe (SafeC has no extern globals);
// c-note: the ternaries become if/else returns, negating the unsigned
// c-note: cast as 0 - (x as unsigned) to wrap for INT_MIN.
var inside_main: i32 = 0;
var abs_called: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn uabs(x: i32) -> c_uint {
    unsafe {
        if (inside_main != 0) {
            abs_called = 1;
        }
    }
    if (x < 0) {
        return (0 as c_uint) - (x as c_uint);
    }
    return x as c_uint;
}
fn ulabs(x: c_long) -> c_ulong {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_long)) {
        return (0 as c_ulong) - (x as c_ulong);
    }
    return x as c_ulong;
}
