// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/restrict-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __restrict__ and the GNU inline specifier are dropped; the
// c-note: compound literal (A){...} becomes an A aggregate with the
// c-note: omitted dummy field zero. Pointer field reads/writes are in
// c-note: unsafe; ptr parameters are copied to locals (E003).
extern "C" {
    fn abort() -> void;
}
struct A { i: i32, dummy: i32 }
fn foo(p: ptr A, q: ptr A) -> A {
    var pp: ptr A = p;
    var qq: ptr A = q;
    var sum: i32 = 0;
    unsafe {
        sum = (*pp).i + (*qq).i;
    }
    return A { i: sum, dummy: 0 };
}
fn bar(p: ptr A) -> void {
    var pp: ptr A = p;
    unsafe {
        *pp = foo(p, p);
        if ((*pp).i != 2) {
            abort();
        }
    }
}
fn main() -> i32 {
    var a: A = A { i: 1, dummy: 0 };
    bar((&a) as ptr A);
    return 0;
}
