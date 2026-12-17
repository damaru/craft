// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr122943.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the noipa attributes are dropped; __builtin_abort becomes abort.
// c-note: the __SIZEOF_INT128__ branch (baz/qux on __int128) is dropped:
// c-note: SafeC has no 128-bit integer type, so only the long long
// c-note: foo/bar switch tests are kept. __LONG_LONG_MAX__ is built by
// c-note: doubling so no oversized literal is needed.
extern "C" {
    fn abort() -> void;
}
fn foo(val: c_longlong) -> c_uchar {
    var result: c_uchar = 0;
    match (val) {
        0 => { result = 1; }
        1 => { result = 2; }
        2 => { result = 3; }
        default => { }
    }
    return result;
}
fn bar(val: c_longlong) -> c_uchar {
    var result: c_uchar = 1;
    match (val) {
        0 => { result = 8; }
        1 => { result = 31; }
        2 => { result = 72; }
        default => { }
    }
    return result;
}
fn main() -> i32 {
    var llmax: c_longlong = 0;
    for (var i: i32 = 0; i < 63; i += 1) {
        llmax = llmax * 2 + 1;
    }
    if (foo(-1) != 0) { abort(); }
    if (foo(0) != 1) { abort(); }
    if (foo(1) != 2) { abort(); }
    if (foo(2) != 3) { abort(); }
    if (foo(3) != 0) { abort(); }
    if (foo(-llmax - 1) != 0) { abort(); }
    if (foo(-llmax) != 0) { abort(); }
    if (foo(-llmax + 1) != 0) { abort(); }
    if (bar(-1) != 1) { abort(); }
    if (bar(0) != 8) { abort(); }
    if (bar(1) != 31) { abort(); }
    if (bar(2) != 72) { abort(); }
    if (bar(3) != 1) { abort(); }
    if (bar(-llmax - 1) != 1) { abort(); }
    if (bar(-llmax) != 1) { abort(); }
    if (bar(-llmax + 1) != 1) { abort(); }
    return 0;
}
