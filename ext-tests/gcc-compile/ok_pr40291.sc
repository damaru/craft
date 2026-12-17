// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40291.c
// tags: portable c89 needs-libc
// c-note: the dg -fpermissive option line is dropped. memcmp is not
// c-note: in cinclude string.h, so it is declared in an extern block
// c-note: with ptr const void arguments; x/y are cast there inside
// c-note: unsafe and z is converted to usize.
extern "C" {
    fn memcmp(a: ptr const void, b: ptr const void, n: usize) -> c_int;
}
fn foo(x: ptr void, y: ptr c_char, z: c_ulonglong) -> i32 {
    var xv: ptr const void = null;
    var yv: ptr const void = null;
    unsafe {
        xv = x as ptr const void;
        yv = y as ptr void as ptr const void;
    }
    var r: c_int = memcmp(xv, yv, z as usize);
    return r as i32;
}
