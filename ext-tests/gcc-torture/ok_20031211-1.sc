// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20031211-1.c
// tags: portable c89 needs-libc
// c-note: the 1-bit bit-field becomes a plain c_uint field with an
// c-note: explicit & 1 mask on the |= assignment (131-style truncation);
// c-note: the var global x is read/written inside unsafe.
struct a { bitfield: c_uint }
var x: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var av: a = a { bitfield: 0 as c_uint };
    unsafe {
        x = 48879 as c_uint;
        av.bitfield = (av.bitfield | x) & (1 as c_uint);
    }
    if (av.bitfield != (1 as c_uint)) {
        abort();
    }
    exit(0);
    return 0;
}
