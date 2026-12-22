// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/dm.c
// tags: portable c89 needs-libc
// c-note: K&R definition normalized. printf comes from cinclude
// c-note: stdio.h. main falls off the end in C; a return 0 is added.
// c-note: struct dm is renamed dm_s (it would collide with fn dm
// c-note: in the shared tag/value namespace).

use io = cinclude("stdio.h");
struct dm_s {
    q: c_uint,
    r: c_uint
}
fn dm(a: c_uint, b: c_uint) -> dm_s {
    var qr: dm_s = dm_s { q: 0, r: 0 };
    qr.q = a / b;
    qr.r = a % b;
    return qr;
}
fn main() -> i32 {
    var qr: dm_s = dm(100 as c_uint, 30 as c_uint);
    io.printf("%u, %u\n", qr.q, qr.r);
    return 0;
}
