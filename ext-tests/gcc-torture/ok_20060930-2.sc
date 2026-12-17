// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20060930-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline)) and the static inline on foo are
// c-note: dropped; __builtin_memcpy of one pointer becomes a direct
// c-note: assignment; foo's void* parameter is renamed vp because s
// c-note: would shadow the global s; all field and pointer work is
// c-note: inside unsafe.
struct S {
    s: ptr S,
}
struct T {
    t: ptr T,
}
var s: S = S { s: null };
var t: T = T { t: null };
extern "C" {
    fn abort() -> void;
}
fn foo(vp: ptr void) -> void {
    unsafe {
        var p: ptr T = vp as ptr T;
        (*p).t = t.t;
    }
}
fn bar(p: ptr void, q: ptr S) -> ptr S {
    unsafe {
        (*q).s = (&s) as ptr S;
    }
    foo(p);
    unsafe {
        return (*q).s;
    }
}
fn main() -> i32 {
    unsafe {
        t.t = (&t) as ptr T;
        var z: ptr S = bar((&s) as ptr S as ptr void, (&s) as ptr S);
        if (z != (((&t) as ptr T) as ptr S)) {
            abort();
        }
    }
    return 0;
}
