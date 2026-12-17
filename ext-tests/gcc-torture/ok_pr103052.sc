// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr103052.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_exit/__builtin_strcmp/__builtin_abort become
// c-note: exit/strcmp/abort. SafeC has no forward declarations, so
// c-note: js_error inlines its checkfutureword and js_pop calls
// c-note: (breaking the js_error/js_pop/checkfutureword cycle);
// c-note: those fns are still defined below for main. The global
// c-note: top becomes top_g, accessed in unsafe.
var top_g: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
fn str_ptr(s: str) -> ptr const c_char {
    var p: ptr const c_char = null;
    unsafe {
        p = raw_ptr(s) as ptr const c_char;
    }
    return p;
}
fn js_throw() -> void {
    exit(0);
}
fn js_error() -> void {
    var e1: str = "foo";
    if (strcmp(str_ptr(e1), str_ptr("const")) == 0) {
        if (e1[0] == 0) {
            js_error();
        } else {
            js_throw();
        }
    }
    var e2: str = "bar";
    if (strcmp(str_ptr(e2), str_ptr("const")) == 0) {
        if (e2[0] == 0) {
            js_error();
        } else {
            js_throw();
        }
    }
    var tv: i32 = 0;
    unsafe {
        top_g = top_g + 1;
        tv = top_g;
    }
    if (tv > 100) {
        js_error();
    }
}
fn js_pop() -> void {
    var tv: i32 = 0;
    unsafe {
        top_g = top_g + 1;
        tv = top_g;
    }
    if (tv > 100) {
        js_error();
    }
}
fn jsC_error(v: str) -> void {
    if (v[0] == 0) {
        js_error();
    }
    js_throw();
}
fn checkfutureword(exp: str) -> void {
    if (strcmp(str_ptr(exp), str_ptr("const")) == 0) {
        jsC_error(exp);
    }
}
fn main() -> i32 {
    checkfutureword("const");
    abort();
    return 0;
}
