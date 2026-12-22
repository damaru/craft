// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr105613.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the GCC vector_size(16) unsigned __int128 typedef V
// c-note: has one 128-bit lane; it is rewritten as the single
// c-note: scalar lane c_ulonglong (every value used fits in 64
// c-note: bits, and all-ones is (0 - 1)). The vector comparison
// c-note: v != 0 becomes the scalar test below.
extern "C" {
    fn abort() -> void;
}
fn foo_fn(v: c_ulonglong, r: ptr c_ulonglong) -> void {
    var rp: ptr c_ulonglong = r;
    unsafe {
        if (v != (0 as c_ulonglong)) {
            *rp = (0 as c_ulonglong) - 1;
        } else {
            *rp = 0 as c_ulonglong;
        }
    }
}
fn main() -> i32 {
    var r: c_ulonglong = 0 as c_ulonglong;
    foo_fn(5 as c_ulonglong, (&r) as ptr c_ulonglong);
    if (r != ((0 as c_ulonglong) - 1)) {
        abort();
    }
    const big_u: u64 = 0x500000005;
    foo_fn(big_u as c_ulonglong, (&r) as ptr c_ulonglong);
    if (r != ((0 as c_ulonglong) - 1)) {
        abort();
    }
    foo_fn(0 as c_ulonglong, (&r) as ptr c_ulonglong);
    if (r != (0 as c_ulonglong)) {
        abort();
    }
    return 0;
}
