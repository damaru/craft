// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20090623-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __restrict dropped. Global x renamed gx (set and read in unsafe).
var gx: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn foo(y: i32) -> i32 {
    unsafe {
        var xp: ptr i32 = gx;
        *xp = y;
        return *xp;
    }
}
fn main() -> i32 {
    var i: i32 = 0;
    unsafe {
        gx = (&i) as ptr i32;
    }
    if (foo(1) != 1) {
        abort();
    }
    return 0;
}
