// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/uabs-3-lib.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: harness library file translated standalone (no main
// c-note: invented): lib/abs.c is inlined here. intmax_t/uintmax_t map
// c-note: to c_longlong/c_ulonglong. The extern inside_main becomes a
// c-note: var global; the __OPTIMIZE__ ABORT_INSIDE_MAIN branch is
// c-note: kept unconditionally. Ternaries become if/else returns,
// c-note: negating unsigned casts as 0 - (x as unsigned).
var inside_main: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn abs(x: i32) -> i32 {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < 0) {
        return 0 - x;
    }
    return x;
}
fn labs(x: c_long) -> c_long {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_long)) {
        return (0 as c_long) - x;
    }
    return x;
}
fn llabs(x: c_longlong) -> c_longlong {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_longlong)) {
        return (0 as c_longlong) - x;
    }
    return x;
}
fn imaxabs(x: c_longlong) -> c_longlong {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_longlong)) {
        return (0 as c_longlong) - x;
    }
    return x;
}
fn uabs(x: i32) -> c_uint {
    unsafe {
        if (inside_main != 0) {
            abort();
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
fn ullabs(x: c_longlong) -> c_ulonglong {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_longlong)) {
        return (0 as c_ulonglong) - (x as c_ulonglong);
    }
    return x as c_ulonglong;
}
fn umaxabs(x: c_longlong) -> c_ulonglong {
    unsafe {
        if (inside_main != 0) {
            abort();
        }
    }
    if (x < (0 as c_longlong)) {
        return (0 as c_ulonglong) - (x as c_ulonglong);
    }
    return x as c_ulonglong;
}
