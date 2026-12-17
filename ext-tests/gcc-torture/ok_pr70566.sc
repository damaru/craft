// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr70566.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: #define NULL becomes null; __attribute__((noinline))
// c-note: dropped; the 1-bit unsigned bit-fields are plain c_uint
// c-note: fields (values 0/1 fit the declared widths and layout
// c-note: is not observed); the f2 parameter is renamed f2v.
extern "C" {
    fn abort() -> void;
}
struct mystruct { f1: c_uint, f2: c_uint, f3: c_uint }
fn myfunc(a: i32, b: ptr void) -> void {
}
fn myfunc2(a: ptr void) -> i32 {
    return 0;
}
fn set_f2(user: ptr mystruct, f2v: i32) -> void {
    unsafe {
        if (((*user).f2) != (f2v as c_uint)) {
            myfunc(myfunc2(null), null);
        } else {
            abort();
        }
    }
}
fn foo(data: ptr void) -> void {
    unsafe {
        var user: ptr mystruct = (data as ptr mystruct);
        if (((*user).f2) == 0) {
            set_f2(user, 1);
        }
    }
}
fn main() -> i32 {
    var a: mystruct = mystruct { f1: 1, f2: 0, f3: 0 };
    unsafe {
        a.f1 = 1;
        a.f2 = 0;
    }
    var p: ptr void = null;
    unsafe {
        p = (&a) as ptr void;
    }
    foo(p);
    return 0;
}
