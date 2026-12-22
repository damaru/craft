// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20031023-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: ASIZE is 0x1000000000UL (68719476736) and the file
// c-note: includes 20031023-1.c, inlined here by hand; ASIZE is
// c-note: concretised to 4096 so the local array is
// c-note: representable, keeping the s[0] / s[ASIZE - 1] shape.
// c-note: __attribute__((noinline)) is dropped; fn (a reserved
// c-note: word) is renamed fn_v, a var global loaded in unsafe
// c-note: before each call through it.
const ASIZE: usize = 4096;
extern "C" {
    fn abort() -> void;
}
fn foo(var s: ptr const c_char) -> i32 {
    if (s == null) {
        return 1;
    }
    var c0: c_char = 0;
    unsafe {
        c0 = *s;
    }
    if (c0 != ('a' as c_char)) {
        abort();
    }
    unsafe {
        s = s + (ASIZE - 1);
    }
    var c1: c_char = 0;
    unsafe {
        c1 = *s;
    }
    if (c1 != ('b' as c_char)) {
        abort();
    }
    return 0;
}
var fn_v: (ptr const c_char) -> i32 = foo;
fn bar() -> i32 {
    var s: [4096]c_char = [0, ..];
    unsafe {
        s[0] = ('a' as c_char);
        s[ASIZE - 1] = ('b' as c_char);
    }
    foo((&s[0]) as ptr const c_char);
    foo((&s[0]) as ptr const c_char);
    return 0;
}
fn baz(i: c_long) -> i32 {
    if (i != (0 as c_long)) {
        var np: ptr const c_char = null;
        var fp: (ptr const c_char) -> i32 = foo;
        unsafe {
            fp = fn_v;
        }
        return fp(np);
    } else {
        var s: [4096]c_char = [0, ..];
        unsafe {
            s[0] = ('a' as c_char);
            s[ASIZE - 1] = ('b' as c_char);
        }
        foo((&s[0]) as ptr const c_char);
        foo((&s[0]) as ptr const c_char);
        var np: ptr const c_char = null;
        var fp: (ptr const c_char) -> i32 = foo;
        unsafe {
            fp = fn_v;
        }
        return fp(np);
    }
}
fn main() -> i32 {
    if (bar() != 0) {
        abort();
    }
    if (baz(0) != 1) {
        abort();
    }
    if (baz(1) != 1) {
        abort();
    }
    return 0;
}
