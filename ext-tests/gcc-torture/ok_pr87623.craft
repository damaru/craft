// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr87623.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the big-endian scalar_storage_order attribute on struct be
// c-note: is dropped: fields are only accessed by name through
// c-note: pointers, so the storage layout is not observed. Pointer
// c-note: field reads are inside unsafe via local pointer copies.
extern "C" {
    fn abort() -> void;
}
struct be_t { pad: [1]c_ushort, a: c_uchar, b: c_uchar }
struct le_t { pad: [3]c_ushort, a: c_uchar, b: c_uchar }
fn a_or_b_different(x: ptr be_t, y: ptr le_t) -> i32 {
    var xp: ptr be_t = x;
    var yp: ptr le_t = y;
    var diff: i32 = 0;
    unsafe {
        if ((*xp).a != (*yp).a || (*xp).b != (*yp).b) {
            diff = 1;
        }
    }
    return diff;
}
fn main() -> i32 {
    var x: be_t = be_t { pad: [0 as c_ushort], a: 1 as c_uchar, b: 2 as c_uchar };
    var y: le_t = le_t { pad: [0 as c_ushort, ..], a: 1 as c_uchar, b: 2 as c_uchar };
    if (a_or_b_different((&x) as ptr be_t, (&y) as ptr le_t) != 0) {
        abort();
    }
    return 0;
}
