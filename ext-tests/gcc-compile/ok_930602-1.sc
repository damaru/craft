// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930602-1.c
// tags: portable c89
// c-note: K&R definition normalised to typed parameters (l and r are
// c-note: c_ushort); the implicit-int return gains a return 0. g is
// c-note: declared extern (i32 argument and return, C89 implicit
// c-note: declaration); the w->f[i] read is inside unsafe.
struct T {
    f: [8]i32
}
extern "C" {
    fn g(x: i32) -> i32;
}
fn f(w: ptr T, l: c_ushort, r: c_ushort) -> i32 {
    var i: i32 = l as i32;
    while (i < (r as i32)) {
        var v: i32 = 0;
        unsafe {
            v = (*w).f[i as usize];
        }
        g(v);
        i += 1;
    }
    return 0;
}
