// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050613-1.c
// tags: portable c89 needs-libc
// c-note: the trailing r[0] (struct C) and flexible r[] (struct D)
// c-note: members become [1]i32 dummies, as the test only passes
// c-note: &obj.a; the designated .a.j initialisers become full
// c-note: struct values. Field reads through the pointer are unsafe.
extern "C" {
    fn abort() -> void;
}
struct A { i: i32, j: i32, k: i32, l: i32 }
struct B { a: A, r: [1]i32 }
struct C { a: A, r: [1]i32 }
struct D { a: A, r: [1]i32 }
fn foo(x: ptr A) -> void {
    unsafe {
        if ((*x).i != 0 || (*x).j != 5 || (*x).k != 0 || (*x).l != 0) {
            abort();
        }
    }
}
fn main() -> i32 {
    var bval: B = B { a: A { i: 0, j: 5, k: 0, l: 0 }, r: [0] };
    var cval: C = C { a: A { i: 0, j: 5, k: 0, l: 0 }, r: [0] };
    var dval: D = D { a: A { i: 0, j: 5, k: 0, l: 0 }, r: [0] };
    var pa: ptr A = null;
    var pb: ptr A = null;
    var pc: ptr A = null;
    unsafe {
        pa = (&bval.a) as ptr A;
        pb = (&cval.a) as ptr A;
        pc = (&dval.a) as ptr A;
    }
    foo(pa);
    foo(pb);
    foo(pc);
    return 0;
}
