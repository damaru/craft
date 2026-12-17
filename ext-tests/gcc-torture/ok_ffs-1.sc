// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ffs-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_ffs is rewritten as a plain first-set-bit scan over
// c-note: the u32 bit pattern. volatile is dropped and the global a is
// c-note: named ga, read inside unsafe.
var ga: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn my_ffs(x: i32) -> i32 {
    var u: u32 = x as u32;
    for (var k: i32 = 0; k < 32; k += 1) {
        if ((u & (1 as u32)) != (0 as u32)) {
            return k + 1;
        }
        u = u >> 1;
    }
    return 0;
}
fn main() -> i32 {
    var av: i32 = 0;
    unsafe {
        av = ga;
    }
    if (my_ffs(av) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
