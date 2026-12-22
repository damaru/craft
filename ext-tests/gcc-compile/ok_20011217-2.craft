// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011217-2.c
// tags: portable c99 gcc-ext
// c-note: __extension__ and the union compound literal become a local
// c-note: union value; reading __i[1] is inside unsafe. The mask
// c-note: 0x800fffff is held in a c_ulonglong local then cast to i32.
union Uf {
    d: f64,
    i: [2]i32
}
fn finite(x: f64) -> i32 {
    var u: Uf = Uf { d: x };
    var i1: i32 = 0;
    var m64: c_ulonglong = 2148532223;
    var msk: i32 = m64 as i32;
    unsafe {
        i1 = u.i[1];
    }
    return ((i1 | msk) + 1) >> 31;
}
fn main() -> i32 {
    var x: f64 = 1.0;
    return finite(x);
}
