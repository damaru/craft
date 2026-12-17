// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/calls-void.c
// tags: portable c89 needs-libc gcc-ext
// c-note: ((T) N)() casts an integer to a function pointer (E314), so
// c-note: the address bytes are copied into a T variable with memcpy
// c-note: and called, as in ok_20010107-1. ((T) r)() (function pointer
// c-note: to function pointer) uses the same memcpy route via a
// c-note: () -> i32 temporary holding f3. The f1..f5 definitions have
// c-note: implicit int return in C and fall off the end; return 0
// c-note: added. The dg lines are dropped.
type T = () -> void;
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn f1() -> i32 {
    var fp: T = null;
    var lp: c_long = 0;
    unsafe {
        memcpy((&fp) as ptr void, (&lp) as ptr const void, sizeof(T));
        fp();
    }
    return 0;
}
fn f2() -> i32 {
    var fp: T = null;
    var lp: c_long = 1000;
    unsafe {
        memcpy((&fp) as ptr void, (&lp) as ptr const void, sizeof(T));
        fp();
    }
    return 0;
}
fn f3() -> i32 {
    var fp: T = null;
    var lp: c_long = 10000000;
    unsafe {
        memcpy((&fp) as ptr void, (&lp) as ptr const void, sizeof(T));
        fp();
    }
    return 0;
}
fn f4(r: i32) -> i32 {
    var fp: T = null;
    var lp: c_long = r as c_long;
    unsafe {
        memcpy((&fp) as ptr void, (&lp) as ptr const void, sizeof(T));
        fp();
    }
    return 0;
}
fn f5() -> i32 {
    var r: () -> i32 = null;
    var src: () -> i32 = f3;
    var fp: T = null;
    unsafe {
        memcpy((&r) as ptr void, (&src) as ptr const void, sizeof(() -> i32));
        memcpy((&fp) as ptr void, (&r) as ptr const void, sizeof(T));
        fp();
    }
    return 0;
}
