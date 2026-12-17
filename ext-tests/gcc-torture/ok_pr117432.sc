// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr117432.c
// tags: portable c99 needs-libc gcc-ext
// c-note: SafeC has no va_list/va_arg, so the variadic baz/qux are
// c-note: concretized per call site into long long and int variants
// c-note: (bazl/bazi/quxl/quxi) taking the first variadic argument as a
// c-note: plain typed parameter; stdarg.h is dropped; noipa dropped.
extern "C" {
    fn abort() -> void;
}
var gr: c_longlong = 0;
fn bazl(tag: i32, v: c_longlong) -> void {
    var rv: c_longlong = 0;
    unsafe {
        rv = gr;
    }
    if (rv == (0 as c_longlong)) {
        unsafe {
            gr = v;
        }
    }
}
fn bazi(tag: i32, v: i32) -> void {
    var rv: c_longlong = 0;
    unsafe {
        rv = gr;
    }
    if (rv == (0 as c_longlong)) {
        unsafe {
            gr = v as c_longlong;
        }
    }
}
fn quxl(v: c_longlong) -> void {
    var rv: c_longlong = 0;
    unsafe {
        rv = gr;
    }
    if (rv == (0 as c_longlong)) {
        unsafe {
            gr = v;
        }
    }
}
fn quxi(v: i32) -> void {
    var rv: c_longlong = 0;
    unsafe {
        rv = gr;
    }
    if (rv == (0 as c_longlong)) {
        unsafe {
            gr = v as c_longlong;
        }
    }
}
fn foo() -> void {
    bazi(1, 0 - 1);
}
fn bar() -> void {
    bazl(1, (0 - 1) as c_longlong);
}
fn corge() -> void {
    quxi(0 - 2);
}
fn fred() -> void {
    quxl((0 - 2) as c_longlong);
}
fn main() -> i32 {
    var rv: c_longlong = 0;
    bar();
    unsafe {
        rv = gr;
    }
    if (rv != ((0 - 1) as c_longlong)) {
        abort();
    }
    foo();
    unsafe {
        rv = gr;
    }
    if (rv != ((0 - 1) as c_longlong)) {
        abort();
    }
    unsafe {
        gr = 0 as c_longlong;
    }
    fred();
    unsafe {
        rv = gr;
    }
    if (rv != ((0 - 2) as c_longlong)) {
        abort();
    }
    corge();
    unsafe {
        rv = gr;
    }
    if (rv != ((0 - 2) as c_longlong)) {
        abort();
    }
    return 0;
}
