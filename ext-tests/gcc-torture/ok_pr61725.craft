// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr61725.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_ffs is rewritten as the plain least-significant-bit
// c-note: scan ffs_fn (1-based index, 0 for zero); __builtin_abort
// c-note: becomes abort; the result local a is renamed av.
extern "C" {
    fn abort() -> void;
}
fn ffs_fn(x: i32) -> i32 {
    var v: c_uint = x as c_uint;
    var n: i32 = 0;
    while (true) {
        if ((v & (1 as c_uint)) != (0 as c_uint)) {
            return n + 1;
        }
        if ((v == (0 as c_uint))) {
            return 0;
        }
        v = v >> (1 as c_uint);
        n += 1;
    }
    return 0;
}
fn main() -> i32 {
    for (var x: i32 = -128; x <= 128; x += 1) {
        var av: i32 = ffs_fn(x);
        if (x == 0 && av != 0) {
            abort();
        }
    }
    return 0;
}
