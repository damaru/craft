// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr43008.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_malloc becomes cinclude stdlib malloc and its
// c-note: cast is in unsafe; __attribute__((malloc)) is dropped.
// c-note: the global int i becomes var i_g; field loads, the
// c-note: &i_g store and the double dereferences are in unsafe.
extern "C" {
    fn abort() -> void;
}
use libc = cinclude("stdlib.h");
struct X_s {
    p: ptr i32
}
var i_g: i32 = 0;
fn my_alloc() -> ptr X_s {
    var p: ptr X_s = null;
    unsafe {
        p = libc.malloc(sizeof(X_s)) as ptr X_s;
        (*p).p = (&i_g) as ptr i32;
    }
    return p;
}
fn main() -> i32 {
    var p: ptr X_s = my_alloc();
    var q: ptr X_s = my_alloc();
    var pp: ptr X_s = p;
    var qp: ptr X_s = q;
    unsafe {
        var ip1: ptr i32 = (*pp).p;
        *ip1 = 1;
        var ip2: ptr i32 = (*qp).p;
        *ip2 = 0;
    }
    var v: i32 = 0;
    unsafe {
        var ip3: ptr i32 = (*pp).p;
        v = *ip3;
    }
    if (v != 0) {
        abort();
    }
    return 0;
}
