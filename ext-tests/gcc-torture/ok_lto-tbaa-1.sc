// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/lto-tbaa-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct tags and globals share one namespace in SafeC, so
// c-note: the tags a/b/c become A_s/B_s/C_s and the globals a/b/c/d/e
// c-note: (and the int ** named ptr) become ga/gb/gc/gd/ge/gptr (the
// c-note: b2/b3 become gb2/gb3); the noinline attribute is dropped;
// c-note: __builtin_abort becomes abort; the void * null assignments
// c-note: and all global reads/writes (including &ge, &gb.b, &gd and
// c-note: the gb3 = gb struct copy) are done on locals inside unsafe.
extern "C" {
    fn abort() -> void;
}
struct A_s {
    b: ptr f32,
}
struct B_s {
    b: ptr i32,
}
struct C_s {
    b: ptr f32,
}
var ga: ptr A_s = null;
var gb: B_s = B_s { b: null };
var gc: ptr C_s = null;
var gd: i32 = 0;
var ge: i32 = 0;
var gb2: B_s = B_s { b: null };
var gb3: B_s = B_s { b: null };
var gptr: ptr ptr i32 = null;
fn use_a(a: ptr A_s) -> void {
}
fn set_b(a: ptr ptr i32) -> void {
    var lp: ptr ptr i32 = a;
    unsafe {
        *lp = (&gd) as ptr i32;
    }
}
fn use_c(a: ptr C_s) -> void {
}
fn retme(val: ptr ptr i32) -> ptr ptr i32 {
    return val;
}
fn main() -> i32 {
    var bp: ptr i32 = null;
    var pp: ptr ptr i32 = null;
    var gp: ptr ptr i32 = null;
    var dp: ptr i32 = null;
    unsafe {
        ga = null;
        bp = (&ge) as ptr i32;
        gb.b = bp;
        pp = (&gb.b) as ptr ptr i32;
    }
    pp = retme(pp);
    unsafe {
        gptr = pp;
        gp = gptr;
    }
    set_b(gp);
    unsafe {
        gb3 = gb;
        bp = gb3.b;
        dp = (&gd) as ptr i32;
    }
    if (bp != dp) {
        abort();
    }
    unsafe {
        gc = null;
    }
    return 0;
}
