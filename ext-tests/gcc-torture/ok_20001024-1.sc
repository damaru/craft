// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20001024-1.c
// tags: portable c89 needs-libc
// c-note: the forward declaration struct a and the unused extern baz prototype
// c-note: are dropped by defining struct a/b before bar (no forward decls in
// c-note: SafeC); restrict is dropped. y->c.v is (*y).c.v inside unsafe; the
// c-note: void*0 argument is a null ptr b; &x is cast to ptr const b.
extern "C" {
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
struct a {
    v: c_long,
    w: c_long,
}
struct b {
    c: a,
    d: a,
}
fn bar(x: i32, y: ptr const b, z: ptr b) -> void {
    unsafe {
        if ((*y).c.v != 0 || (*y).c.w != 250000 || (*y).d.v != 0 || (*y).d.w != 250000) {
            abort();
        }
    }
}
fn foo() -> void {
    var x: b = b { c: a { v: 0, w: 0 }, d: a { v: 0, w: 0 } };
    x.c.v = 0;
    x.c.w = 250000;
    x.d = x.c;
    var np: ptr b = null;
    var yp: ptr const b = null;
    unsafe {
        yp = (&x) as ptr const b;
    }
    bar(0, yp, np);
}
fn main() -> i32 {
    foo();
    exit(0);
    return 0;
}
