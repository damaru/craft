// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050929-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the file-scope compound literals become local A/B objects
// c-note: in main (a1-a3, bobj) with eobj pointing at them, as SafeC
// c-note: cannot form such pointers in a global initializer; the
// c-note: nested pointer-chain reads are inside unsafe via temps.
extern "C" {
    fn abort() -> void;
}
struct A { i: i32, j: i32 }
struct B { a: ptr A, b: ptr A }
struct C { c: ptr B, d: ptr A }
fn main() -> i32 {
    var a1: A = A { i: 1, j: 2 };
    var a2: A = A { i: 3, j: 4 };
    var a3: A = A { i: 5, j: 6 };
    var bobj: B = B { a: (&a1) as ptr A, b: (&a2) as ptr A };
    var eobj: C = C { c: (&bobj) as ptr B, d: (&a3) as ptr A };
    unsafe {
        var bp: ptr B = eobj.c;
        var ap1: ptr A = (*bp).a;
        var ap2: ptr A = (*bp).b;
        var ap3: ptr A = eobj.d;
        if ((*ap1).i != 1 || (*ap1).j != 2) {
            abort();
        }
        if ((*ap2).i != 3 || (*ap2).j != 4) {
            abort();
        }
        if ((*ap3).i != 5 || (*ap3).j != 6) {
            abort();
        }
    }
    return 0;
}
