// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr15262-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_malloc(sizeof(*locp)) becomes an extern "C" malloc
// c-note: with sizeof(A); the returned ptr void is cast to ptr A inside
// c-note: unsafe. Field and dereference accesses go through copied
// c-note: locals inside unsafe, and &locp->i is spelled (&(*locp).i).
extern "C" {
    fn abort() -> void;
    fn malloc(n: usize) -> ptr void;
}
struct A { t: i32, i: i32 }
fn foo() -> i32 {
    return 3;
}
fn main() -> i32 {
    var loc: A = A { t: 0, i: 0 };
    var locp: ptr A = null;
    var f: f32 = 3.0;
    var g: f32 = 2.0;
    var p: ptr f32 = null;
    if (foo() != 0) { p = (&g) as ptr f32; } else { p = (&f) as ptr f32; }
    var pv: f32 = 0.0;
    unsafe { pv = *p; }
    if (pv > 0.0) { g = 1.0; }
    var mp: ptr void = malloc(sizeof(A));
    var t355: i32 = 0;
    unsafe {
        locp = mp as ptr A;
        (*locp).i = 10;
        t355 = (*locp).i;
        var t356: ptr i32 = (&(*locp).i) as ptr i32;
        *t356 = 1;
        t355 = (*locp).i;
    }
    if (t355 != 1) { abort(); }
    return 0;
}
