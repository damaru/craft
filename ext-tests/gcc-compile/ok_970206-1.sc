// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/970206-1.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 option dropped. The parameter this is renamed
// c-note: this_ptr (this is not usable as a SafeC parameter name). g is
// c-note: an implicit declaration in C and becomes an extern one. The
// c-note: *this read is inside unsafe.
struct Rect {
    iA: i32,
    iB: i32,
    iC: i32,
    iD: i32
}
extern "C" {
    fn g(v: i32, r: Rect) -> i32;
}
fn f(this_ptr: ptr const i32, arect: Rect) -> void {
    var v: i32 = 0;
    unsafe {
        v = *this_ptr;
    }
    var z: i32 = g(v, arect);
}
