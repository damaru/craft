// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr99751.c
// tags: portable c89 needs-libc gcc-ext
// c-note: ptr2 = &ptr1 is built inside store_to_c in unsafe (no
// c-note: item-level borrowing of a var global) and the store goes
// c-note: through a local copy of ptr2; global reads are in unsafe.
var ptr1_g: ptr i32 = null;
var ptr2_g: ptr ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn identity_fn(p: ptr i32) -> ptr i32 {
    return p;
}
fn store_to_c(p: ptr i32) -> void {
    var rv: ptr i32 = identity_fn(p);
    unsafe {
        ptr2_g = (&ptr1_g) as ptr ptr i32;
        var pp: ptr ptr i32 = ptr2_g;
        *pp = rv;
    }
}
fn main() -> i32 {
    var f: i32 = 0;
    store_to_c((&f) as ptr i32);
    var got: ptr i32 = null;
    unsafe {
        got = ptr1_g;
    }
    unsafe {
        if (got != ((&f) as ptr i32)) {
            abort();
        }
    }
    return 0;
}
