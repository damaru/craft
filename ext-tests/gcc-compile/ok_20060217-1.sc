// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20060217-1.c
// tags: portable c89 gcc-ext
// c-note: the empty __asm__("" : "=r" (v) ...) barrier is dropped
// c-note: (the assignment it guarded is kept plain); register int
// c-note: becomes a plain local.
struct U { u: [256]c_uint }
struct S {
    u: i32,
    v: i32,
    w: i32,
    x: i32,
    s: [255]i32
}
fn foo(x: ptr U, y: ptr S) -> i32 {
    for (var i: i32 = 0; i < 255; i += 1) {
        unsafe {
            var v: c_uint = (*x).u[(i + 1) as usize];
            (*y).s[i as usize] = v as i32;
        }
    }
    return 0;
}
