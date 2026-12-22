// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr65401.c
// tags: portable c99 needs-libc needs-cpp gcc-ext
// c-note: __BYTE_ORDER__ is resolved to little-endian (the target
// c-note: order): foo becomes the identity byte compose and bar
// c-note: the byte swap, done on the ushort values instead of by
// c-note: reinterpreting the array through an unsigned char*
// c-note: (same little-endian result); the sizeof guard is
// c-note: dropped; struct S is renamed S_s; attributes dropped;
// c-note: __builtin_abort becomes abort.
extern "C" {
    fn abort() -> void;
}
struct S_s { s: [64]c_ushort }
fn foo_fn(x: ptr S_s) -> void {
    var xp: ptr S_s = x;
    unsafe {
        for (var i: i32 = 0; i < 64; i += 1) {
            var v: c_ushort = (*xp).s[i as usize];
            var lo: c_uint = (v as c_uint) & (255 as c_uint);
            var hi: c_uint = ((v as c_uint) >> (8 as c_uint)) & (255 as c_uint);
            (*xp).s[i as usize] = ((lo | (hi << (8 as c_uint))) as c_ushort);
        }
    }
}
fn bar_fn(x: ptr S_s) -> void {
    var xp: ptr S_s = x;
    unsafe {
        for (var i: i32 = 0; i < 64; i += 1) {
            var v: c_ushort = (*xp).s[i as usize];
            var lo: c_uint = (v as c_uint) & (255 as c_uint);
            var hi: c_uint = ((v as c_uint) >> (8 as c_uint)) & (255 as c_uint);
            (*xp).s[i as usize] = (((lo << (8 as c_uint)) | hi) as c_ushort);
        }
    }
    return;
}
fn main() -> i32 {
    var s: S_s = S_s { s: [0 as c_ushort, ..] };
    for (var i2: i32 = 0; i2 < 64; i2 += 1) {
        s.s[i2 as usize] = ((i2 + ((64 - i2) << 8)) as c_ushort);
    }
    foo_fn((&s) as ptr S_s);
    for (var j2: i32 = 0; j2 < 64; j2 += 1) {
        if (s.s[j2 as usize] != ((j2 + ((64 - j2) << 8)) as c_ushort)) {
            abort();
        }
    }
    for (var k2: i32 = 0; k2 < 64; k2 += 1) {
        s.s[k2 as usize] = ((k2 + ((64 - k2) << 8)) as c_ushort);
    }
    bar_fn((&s) as ptr S_s);
    for (var m2: i32 = 0; m2 < 64; m2 += 1) {
        if (s.s[m2 as usize] != (((64 - m2) + (m2 << 8)) as c_ushort)) {
            abort();
        }
    }
    return 0;
}
