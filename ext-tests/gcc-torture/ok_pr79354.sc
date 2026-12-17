// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr79354.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__ dropped; asm volatile memory barriers dropped;
// c-note: __builtin_memcpy becomes a plain memcpy extern call with the
// c-note: size concretised to 4 as usize; global accesses and the pointer
// c-note: parameter copy are in unsafe.
var b: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var e: f32 = 0.0;
var d: c_ulong = 0 as c_ulong;
extern "C" {
    fn abort() -> void;
    fn memcpy(dst: ptr void, src: ptr const void, n: usize) -> ptr void;
}
fn foo(a: ptr i32) -> void {
    var lp: ptr i32 = a;
    unsafe {
        g = 0;
        while (g < 32) {
            if (f != 0) {
                e = d as f32;
                memcpy((&b) as ptr void, (&e) as ptr const void, 4 as usize);
                b = *lp;
            }
            g += 1;
        }
    }
}
fn main() -> i32 {
    var h: i32 = 5;
    unsafe {
        f = 1;
        foo((&h) as ptr i32);
        foo((&b) as ptr i32);
    }
    return 0;
}
