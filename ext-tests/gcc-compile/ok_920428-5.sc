// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920428-5.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The single unsigned 1-bit field
// c-note: becomes a plain c_uint field; the copied value is masked to
// c-note: 1 bit. The typedef-to-pointer is spelled with a named struct
// c-note: and type alias. The dereferences are inside unsafe.
struct sb0_s {
    b0: c_uint
}
type tptr = ptr sb0_s;
fn x(a: tptr, b: tptr) -> void {
    var v: c_uint = 0;
    unsafe {
        v = (*a).b0;
        (*b).b0 = v & (1 as c_uint);
    }
}
