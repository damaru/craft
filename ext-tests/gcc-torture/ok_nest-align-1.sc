// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/nest-align-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the nested function bar is rewritten as barp taking a ptr
// c-note: (SafeC has no nested functions); barp/checkp copy the ptr
// c-note: parameter to a local before dereferencing. The aligned
// c-note: typedef on int gives alignment 4 (alignof(int)), so the mask
// c-note: is 3; <stddef.h> is inlined (ptrdiff_t unused after the cast
// c-note: to usize, which needs unsafe).
extern "C" {
    fn abort() -> void;
}
fn barp(p: ptr i32) -> void {
    var pp: ptr i32 = p;
    unsafe {
        *pp = 0 - 20;
    }
}
fn checkp(i: ptr i32) -> void {
    var pp: ptr i32 = i;
    var addr: usize = 0 as usize;
    unsafe {
        *pp = 20;
        addr = pp as usize;
    }
    if ((addr & (3 as usize)) != (0 as usize)) {
        abort();
    }
}
fn foo() -> void {
    var jj: i32 = 0;
    barp((&jj) as ptr i32);
    if (jj != (0 - 20)) {
        abort();
    }
    checkp((&jj) as ptr i32);
    if (jj != 20) {
        abort();
    }
}
fn main() -> i32 {
    foo();
    return 0;
}
