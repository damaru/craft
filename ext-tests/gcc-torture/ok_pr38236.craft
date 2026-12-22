// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr38236.c
// tags: portable c89 needs-libc
// c-note: __attribute__((noinline)) is dropped; pointer parameters
// c-note: are copied to var locals before dereference (E003) and the
// c-note: dereferences are in unsafe.
extern "C" {
    fn abort() -> void;
}
struct X_s {
    i: i32
}
fn foo(p: ptr X_s, q: ptr i32, a: i32, b: i32) -> i32 {
    var pp: ptr X_s = p;
    var qq: ptr i32 = q;
    var x: X_s = X_s { i: 0 };
    var y: X_s = X_s { i: 0 };
    var r: i32 = 0;
    if (a != 0) {
        pp = (&x) as ptr X_s;
    }
    if (b != 0) {
        qq = (&x.i) as ptr i32;
    } else {
        qq = (&y.i) as ptr i32;
    }
    unsafe {
        *qq = 1;
        r = (*pp).i;
    }
    return r;
}
fn main() -> i32 {
    if (foo(null, null, 1, 1) != 1) {
        abort();
    }
    return 0;
}
