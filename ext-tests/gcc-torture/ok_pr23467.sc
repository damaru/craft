// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr23467.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((aligned(8))) on s1.a becomes
// c-note: pragma(align(8)) on struct s1. The anonymous outer struct
// c-note: is named struct_outer. The address test is done on a
// c-note: ptr-to-usize cast inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
pragma(align(8))
struct s1 { a: i32 }
struct struct_outer { c: c_char, m: s1 }
var v: struct_outer = struct_outer { c: 0, m: s1 { a: 0 } };
fn main() -> i32 {
    unsafe {
        var addr: usize = (&v.m) as ptr s1 as usize;
        if ((addr & (7 as usize)) != 0 as usize) {
            abort();
        }
    }
    exit(0);
    return 0;
}
