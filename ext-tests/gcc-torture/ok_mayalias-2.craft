// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mayalias-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the struct typedef is renamed test_s (test is reserved);
// c-note: the __may_alias__ attribute is dropped (see mayalias-1);
// c-note: p->x is (*p).x on a local pointer inside unsafe;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct test_s {
    x: c_short,
}
fn f() -> i32 {
    var a: i32 = 10;
    var p: ptr test_s = null;
    unsafe {
        p = (&a) as ptr test_s;
        (*p).x = 1 as c_short;
    }
    return a;
}
fn main() -> i32 {
    if (f() == 10) {
        abort();
    }
    return 0;
}
