// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr40022.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the empty asm volatile ("" : : "g" (x) : "memory") in foo
// c-note: is dropped (an empty clobber with no effect on the value);
// c-note: __attribute__((noinline)) is dropped. Self-referential
// c-note: ptr fields, ptr-ptr locals and global accesses are in
// c-note: unsafe; pointer chains in main are loaded stepwise.
extern "C" {
    fn abort() -> void;
}
struct A_s {
    a: ptr A_s
}
struct B_s {
    b: ptr A_s
}
var d_g: B_s = B_s { b: null };
var e_g: A_s = A_s { a: null };
var f_g: A_s = A_s { a: null };
var g_g: A_s = A_s { a: null };
fn foo(x: ptr A_s) -> ptr A_s {
    return x;
}
fn bar(w: ptr B_s, x: ptr A_s, y: ptr A_s, z: ptr A_s) -> void {
    var wp: ptr B_s = w;
    var c: ptr ptr A_s = null;
    var cv: ptr A_s = null;
    unsafe {
        c = (&(*wp).b) as ptr ptr A_s;
        *c = foo(x);
        cv = *c;
        while (cv != null) {
            c = (&((**c).a)) as ptr ptr A_s;
            cv = *c;
        }
        *c = foo(y);
        cv = *c;
        while (cv != null) {
            c = (&((**c).a)) as ptr ptr A_s;
            cv = *c;
        }
        *c = foo(z);
    }
}
fn main() -> i32 {
    unsafe {
        f_g.a = (&g_g) as ptr A_s;
        bar((&d_g) as ptr B_s, (&e_g) as ptr A_s, (&f_g) as ptr A_s, null);
    }
    var p0: ptr A_s = null;
    var p1: ptr A_s = null;
    var p2: ptr A_s = null;
    var p3: ptr A_s = null;
    unsafe {
        p0 = d_g.b;
        if (p0 != null) {
            p1 = (*p0).a;
        }
        if (p1 != null) {
            p2 = (*p1).a;
        }
        if (p2 != null) {
            p3 = (*p2).a;
        }
    }
    if (p0 == null || p1 == null || p2 == null || p3 != null) {
        abort();
    }
    return 0;
}
