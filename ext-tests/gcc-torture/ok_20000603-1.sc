// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000603-1.c
// tags: portable c89 needs-libc
// c-note: struct tags s1/s2 and union u become S1/S2/U; the local union a
// c-note: is initialized through its first member x; union field accesses
// c-note: and taking &a.x / &a.y are inside unsafe, as are f's pointer
// c-note: field writes/reads through a and b.
struct S1 { d: f64 }
struct S2 { d: f64 }
union U { x: S1, y: S2 }
extern "C" {
    fn abort() -> void;
}
fn f(a: ptr S1, b: ptr S2) -> f64 {
    unsafe {
        (*a).d = 1.0;
        return (*b).d + 1.0;
    }
}
fn main() -> i32 {
    unsafe {
        var a: U = U { x: S1 { d: 0.0 } };
        a.x.d = 0.0;
        if (f((&a.x) as ptr S1, (&a.y) as ptr S2) != 2.0) {
            abort();
        }
    }
    return 0;
}
