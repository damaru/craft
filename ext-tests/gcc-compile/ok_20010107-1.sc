// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010107-1.c
// tags: portable c89 gcc-ext
// c-note: calling through a cast of x+2 to a function pointer is E314
// c-note: (cannot cast ptr to a function type); the pointer bytes are
// c-note: copied into a function-pointer variable with memcpy instead.
var x: [4]c_ulong = [0, ..];
extern "C" {
    fn memcpy(d: ptr void, s: ptr const void, n: usize) -> ptr void;
}
fn foo() -> void {
    var fp: () -> void = null;
    unsafe {
        var src: ptr c_ulong = (&x[2]) as ptr c_ulong;
        memcpy((&fp) as ptr void, src as ptr const void, sizeof(() -> void));
        fp();
    }
}