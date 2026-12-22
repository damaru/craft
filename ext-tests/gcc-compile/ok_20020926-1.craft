// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20020926-1.c
// tags: portable c89 needs-libc
// c-note: extern int gi becomes a zero-initialised var global read in
// c-note: unsafe; the fall-off-the-end of bar becomes return 0.0.
extern "C" {
    fn foo1(a: i32, b: i32) -> i32;
    fn foo2(a: i32, b: i32) -> void;
    fn foo3(a: i32) -> f32;
}
var gi: i32 = 0;
fn bar(i1: i32, i2: i32) -> f32 {
    if (i2 != 0) {
        var i3: i32 = 0;
        var giv: i32 = 0;
        unsafe {
            giv = gi;
        }
        i3 = foo1(i1, giv);
        foo2(i1, i3);
        return 0.0;
    }
    return foo3(i2);
}
