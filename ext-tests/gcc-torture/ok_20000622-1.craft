// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000622-1.c
// tags: portable c89 needs-libc
// c-note: long maps to c_long; pointer-to-integer (long)c and
// c-note: integer-to-pointer (void *)12 are inside unsafe; baz's void *
// c-note: parameter is ptr void; foo returns 0 after its abort test.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(a: c_long, b: c_long, c: c_long) -> c_long {
    if (a != 12 || b != 1 || c != 11) {
        abort();
    }
    return 0;
}
fn bar(a: c_long, b: c_long) -> c_long {
    return b;
}
fn baz(a: c_long, b: c_long, c: ptr void) -> void {
    var d: c_long = 0;
    unsafe {
        d = c as c_long;
    }
    foo(d, bar(a, 1), b);
}
fn main() -> i32 {
    var p: ptr void = null;
    unsafe {
        p = (12 as c_long) as ptr void;
    }
    baz(10, 11, p);
    exit(0);
    return 0;
}
