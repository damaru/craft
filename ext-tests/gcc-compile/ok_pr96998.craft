// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr96998.c
// tags: portable c89 gcc-ext
// c-note: the dg ARM target line is dropped. The forward
// c-note: struct c declaration is reordered before its
// c-note: definition (forward declarations are E201) and the
// c-note: tentative struct c d becomes a defined var global.
// c-note: The empty asm("") barrier is dropped; the pointer
// c-note: into the global array is formed inside unsafe.
struct c_s {
    e: [1]i32
}
var d: c_s = c_s { e: [0] };
extern "C" {
    fn h() -> i32;
}
fn f() -> void {
    var g: i32 = 0;
    while (true) {
        var ip: ptr i32 = null;
        unsafe {
            ip = (&d.e[g as usize]) as ptr i32;
        }
        g = h();
    }
}
