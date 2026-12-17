// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr17252.c
// tags: portable c89 needs-libc
// c-note: a points at itself ((char *)&a); a[0]++ increments the first
// c-note: byte of the pointer value itself and is sequenced as a read,
// c-note: add one, and a store through the pointer index, inside unsafe.
// c-note: The file-scope var a is read and written only inside unsafe.
extern "C" {
    fn abort() -> void;
}
var a: ptr c_char = null;
fn main() -> i32 {
    unsafe {
        a = (&a) as ptr c_char;
        var b0: c_char = a[0];
        a[0] = ((b0 as i32) + 1) as c_char;
        if (a == ((&a) as ptr c_char)) { abort(); }
    }
    return 0;
}
