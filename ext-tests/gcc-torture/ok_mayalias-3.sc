// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/mayalias-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the struct typedef is renamed test_s (test is reserved)
// c-note: and the global test *p becomes gp (a var global written and
// c-note: read inside unsafe); the __may_alias__ attribute is dropped;
// c-note: K&R-style g has no return value in C use, so it gains a
// c-note: return 0 here; *p = s is a struct store through a local
// c-note: pointer copy inside unsafe; __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct test_s {
    x: c_short,
}
var gp: ptr test_s = null;
fn g(a: ptr i32) -> i32 {
    var ap: ptr test_s = null;
    unsafe {
        ap = a as ptr test_s;
        gp = ap;
    }
    return 0;
}
fn f() -> i32 {
    var a: i32 = 0;
    var ap: ptr i32 = null;
    unsafe {
        ap = (&a) as ptr i32;
    }
    g(ap);
    a = 10;
    var s: test_s = test_s { x: 1 as c_short };
    var pp: ptr test_s = null;
    unsafe {
        pp = gp;
        *pp = s;
    }
    return a;
}
fn main() -> i32 {
    if (f() == 10) {
        abort();
    }
    return 0;
}
