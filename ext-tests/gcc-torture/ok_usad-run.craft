// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/usad-run.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the extern abs declaration keeps its c89 shape (attributes
// c-note: __nothrow__/__leaf__/__const__ dropped); unsigned char
// c-note: becomes c_uchar and differences are promoted to i32 with as;
// c-note: ptr params are copied to locals (immutable bindings) and
// c-note: indexing/pointer arithmetic/dereference writes are in unsafe;
// c-note: signed c_uchar wraps use (0 - value) as c_uchar.
extern "C" {
    fn abort() -> void;
    fn abs(x: i32) -> i32;
}
fn foo(w: ptr c_uchar, i: i32, x: ptr c_uchar, j: i32) -> i32 {
    var tot: i32 = 0;
    var wp: ptr c_uchar = w;
    var xp: ptr c_uchar = x;
    for (var a: i32 = 0; a < 16; a += 1) {
        for (var b: i32 = 0; b < 16; b += 1) {
            unsafe {
                tot += abs((wp[b] as i32) - (xp[b] as i32));
            }
        }
        unsafe {
            wp = wp + i;
            xp = xp + j;
        }
    }
    return tot;
}
fn bar(w: ptr c_uchar, x: ptr c_uchar, i: i32, result: ptr i32) -> void {
    var rp: ptr i32 = result;
    unsafe {
        *rp = foo(w, 16, x, i);
    }
}
fn main() -> i32 {
    var m: [256]c_uchar = [0 as c_uchar, ..];
    var n: [256]c_uchar = [0 as c_uchar, ..];
    var sum: i32 = 0;
    for (var i: i32 = 0; i < 256; i += 1) {
        if ((i % 2) == 0) {
            m[i] = (((i % 8) * 2) + 1) as c_uchar;
            n[i] = (0 - (i % 8)) as c_uchar;
        } else {
            m[i] = (0 - (((i % 8) * 2) + 2)) as c_uchar;
            n[i] = (0 - ((i % 8) >> 1)) as c_uchar;
        }
    }
    bar((&m[0]) as ptr c_uchar, (&n[0]) as ptr c_uchar, 16, (&sum) as ptr i32);
    if (sum != 32384) {
        abort();
    }
    return 0;
}
