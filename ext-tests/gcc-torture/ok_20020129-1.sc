// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20020129-1.c
// tags: portable c89 needs-libc
// c-note: chained assignment x->b2 = a = y->b2 is split into two statements;
// c-note: the for(; a; a = a->a1) loop becomes while a != null; globals x and
// c-note: y are zero-initialized with explicit aggregate literals.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
struct D { d1: i32, d2: ptr D }
struct C { c1: D, c2: c_long, c3: c_long, c4: c_long, c5: c_long, c6: c_long }
struct A { a1: ptr A, a2: ptr C }
struct B { b1: C, b2: ptr A }
var x: B = B {
    b1: C { c1: D { d1: 0, d2: null }, c2: 0 as c_long, c3: 0 as c_long, c4: 0 as c_long, c5: 0 as c_long, c6: 0 as c_long },
    b2: null
};
var y: B = B {
    b1: C { c1: D { d1: 0, d2: null }, c2: 0 as c_long, c3: 0 as c_long, c4: 0 as c_long, c5: 0 as c_long, c6: 0 as c_long },
    b2: null
};

fn foo(x: ptr B, y: ptr B) -> void {
    unsafe {
        if (*x).b2 == null {
            var a: ptr A = (*y).b2;
            (*x).b2 = a;
            (*y).b2 = null;
            while a != null {
                (*a).a2 = (&(*x).b1) as ptr C;
                a = (*a).a1;
            }
        }
        if (*y).b2 != null {
            abort();
        }
        if (*x).b1.c3 == (-1 as c_long) {
            (*x).b1.c3 = (*y).b1.c3;
            (*x).b1.c4 = (*y).b1.c4;
            (*y).b1.c3 = -1 as c_long;
            (*y).b1.c4 = 0 as c_long;
        }
        if (*y).b1.c3 != (-1 as c_long) {
            abort();
        }
    }
}

fn main() -> i32 {
    unsafe {
        y.b1.c1.d1 = 6;
        y.b1.c3 = 145 as c_long;
        y.b1.c4 = 2448 as c_long;
        x.b1.c3 = -1 as c_long;
        foo((&x) as ptr B, (&y) as ptr B);
    }
    exit(0);
    return 0;
}
