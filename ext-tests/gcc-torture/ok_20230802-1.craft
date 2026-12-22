// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20230802-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: __attribute__((noipa)) dropped; volatile parameters/locals
// c-note: become plain values (the volatile and non-volatile variants
// c-note: compute the same result here); __builtin_abort becomes abort();
// c-note: main gets a trailing return 0; t is converted to c_uint at
// c-note: each call.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((x as c_longlong) & (y as c_longlong));
}
fn foo_v(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((x as c_longlong) & (y as c_longlong));
}
fn bar(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((x as c_longlong) ^ (y as c_longlong));
}
fn bar_v(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((x as c_longlong) ^ (y as c_longlong));
}
fn baz(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((y as c_longlong) ^ (x as c_longlong));
}
fn baz_v(x: c_uint) -> c_longlong {
    var y: i32 = x as i32;
    y = ~y;
    return ((y as c_longlong) ^ (x as c_longlong));
}
fn main() -> i32 {
    for (var t: i32 = -1; t <= 1; t += 1) {
        if (foo(t as c_uint) != foo_v(t as c_uint)) {
            abort();
        }
        if (bar(t as c_uint) != bar_v(t as c_uint)) {
            abort();
        }
        if (baz(t as c_uint) != baz_v(t as c_uint)) {
            abort();
        }
    }
    return 0;
}
