// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/20010124-1-lib.c
// tags: portable c89 needs-libc gcc-ext
// c-note: harness helper library translated standalone (no main): f and g are
// c-note: kept as fns; anonymous nested structs are named U_a/U_b. The extern
// c-note: int inside_main becomes a zero-initialised var global inside_main
// c-note: (SafeC has no extern globals), read inside unsafe. memcpy's ptr
// c-note: params are immutable bindings, so allocation uses local dst/src;
// c-note: void* ordering/arithmetic is written through usize casts because
// c-note: ptr - ptr and weak pointer ordering are restricted. while (len--)
// c-note: is l > 0 { l -= 1; ... }; *dst++ = *src++ is sequenced as store
// c-note: then pointer increments inside unsafe. Pointer casts are unsafe.
var inside_main: i32 = 0;
struct S {
    stuff: [1024]c_char,
}
struct U_a {
    space: i32,
    s: S,
}
struct U_b {
    s: S,
    space: i32,
}
union U {
    a: U_a,
    b: U_b,
}
extern "C" {
    fn abort() -> void;
}
fn f(p: ptr S) -> S {
    unsafe {
        return *p;
    }
}
fn g(p: ptr U) -> void {
}
fn memcpy(a: ptr void, b: ptr const void, var len: usize) -> ptr void {
    var inside: i32 = 0;
    unsafe {
        inside = inside_main;
    }
    if (inside != 0) {
        var au: usize = 0;
        var bu: usize = 0;
        unsafe {
            au = a as usize;
            bu = b as usize;
        }
        if (au < bu && au + len > bu) {
            abort();
        }
        if (bu < au && bu + len > au) {
            abort();
        }
        return a;
    } else {
        var dst: ptr c_char = null;
        var src: ptr const c_char = null;
        unsafe {
            dst = a as ptr c_char;
            src = b as ptr const c_char;
        }
        while len > 0 {
            len -= 1;
            unsafe {
                *dst = *src;
                dst = dst + 1;
                src = src + 1;
            }
        }
        return a;
    }
}
