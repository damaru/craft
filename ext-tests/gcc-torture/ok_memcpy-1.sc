// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/memcpy-1.c
// tags: portable c89 needs-libc
// c-note: STACK_SIZE is undefined, so MEMCPY_SIZE is 1 << 17 as in the
// c-note: source; memcpy/memset come from cinclude string.h. Distinct
// c-note: loop variables per loop (SafeC rejects a second for-var of the
// c-note: same name in one block).
use cs = cinclude("string.h");
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn copy(o: ptr void, i: ptr const void, l: c_uint) -> ptr void {
    unsafe {
        return cs.memcpy(o, i, l as usize);
    }
}
fn main() -> i32 {
    var src: [131072]c_uchar = [0 as c_uchar, ..];
    var dst: [131072]c_uchar = [0 as c_uchar, ..];
    for (var i: i32 = 0; i < 131072; i += 1) {
        src[i] = i as c_uchar;
        dst[i] = 0 as c_uchar;
    }
    unsafe {
        cs.memcpy((&dst[0]) as ptr void, (&src[0]) as ptr const void, 1024 as usize);
    }
    for (var j: i32 = 0; j < 1024; j += 1) {
        if (dst[j] != (j as c_uchar)) {
            abort();
        }
    }
    unsafe {
        cs.memset((&dst[0]) as ptr void, 1, 1024 as usize);
    }
    for (var k: i32 = 0; k < 1024; k += 1) {
        if (dst[k] != (1 as c_uchar)) {
            abort();
        }
    }
    unsafe {
        cs.memcpy((&dst[0]) as ptr void, (&src[0]) as ptr const void, 131072 as usize);
    }
    for (var m: i32 = 0; m < 131072; m += 1) {
        if (dst[m] != (m as c_uchar)) {
            abort();
        }
    }
    unsafe {
        cs.memset((&dst[0]) as ptr void, 0, 131072 as usize);
    }
    for (var n: i32 = 0; n < 131072; n += 1) {
        if (dst[n] != (0 as c_uchar)) {
            abort();
        }
    }
    unsafe {
        copy((&dst[0]) as ptr void, (&src[0]) as ptr const void, 1024 as c_uint);
    }
    for (var p: i32 = 0; p < 1024; p += 1) {
        if (dst[p] != (p as c_uchar)) {
            abort();
        }
    }
    unsafe {
        cs.memset((&dst[0]) as ptr void, 0, 131072 as usize);
    }
    unsafe {
        copy((&dst[0]) as ptr void, (&src[0]) as ptr const void, 131072 as c_uint);
    }
    for (var q: i32 = 0; q < 131072; q += 1) {
        if (dst[q] != (q as c_uchar)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
