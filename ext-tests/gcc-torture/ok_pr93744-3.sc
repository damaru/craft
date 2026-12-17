// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93744-3.c
// tags: portable c89 needs-libc gcc-ext
// c-note: w++ used as a value is sequenced (old value saved, then w
// c-note: incremented); -(x < y) becomes an explicit -1/0 i32. Global w
// c-note: accesses are inside unsafe. __builtin_abort becomes abort.
var w_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo(x: i32, y: i32, z: i32) -> i32 {
    var old: i32 = 0;
    unsafe {
        old = w_g;
        w_g += 1;
    }
    var neg: i32 = 0;
    if (x < y) {
        neg = 0 - 1;
    }
    var r: i32 = z + ((old - z) & neg);
    return r;
}
fn main() -> i32 {
    unsafe {
        w_g = 4;
    }
    var r1: i32 = foo(5, 7, 12);
    var wv: i32 = 0;
    unsafe {
        wv = w_g;
    }
    if (r1 != 4 || wv != 5) {
        abort();
    }
    var r2: i32 = foo(7, 5, 12);
    unsafe {
        wv = w_g;
    }
    if (r2 != 12 || wv != 6) {
        abort();
    }
    return 0;
}
