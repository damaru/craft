// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011114-4.c
// tags: portable c89
// c-note: static inline becomes plain fn; register is dropped. The
// c-note: do-while loops become while (true) with a break test. The
// c-note: mask ~(-1L >> 7) is 0 and is written in typed form. x is a
// c-note: var parameter because the body assigns to it.
fn foo(var x: c_long) -> i32 {
    var a: i32 = 0;
    var b: c_uint = 0;
    while (true) {
        b = (x & (127 as c_long)) as c_uint;
        x = (x >> (7 as c_long)) | (~(((0 as c_long) - 1) >> (7 as c_long)));
        a += 1;
        if (!((x != 0 || ((b & (64 as c_uint)) != (0 as c_uint))) && (x != -1 || ((b & (64 as c_uint)) == (0 as c_uint))))) {
            break;
        }
    }
    return a;
}
fn bar(var x: c_ulong) -> i32 {
    var a: i32 = 0;
    var b: c_uint = 0;
    while (true) {
        b = (x & (127 as c_ulong)) as c_uint;
        x = x >> (7 as c_ulong);
        a += 1;
        if (x == (0 as c_ulong)) {
            break;
        }
    }
    return a;
}
fn baz(x: c_ulong, y: i32) -> i32 {
    if (y != 0) {
        return foo(x as c_long);
    } else {
        return bar(x);
    }
}
