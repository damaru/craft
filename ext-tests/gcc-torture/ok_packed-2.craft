// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/packed-2.c
// tags: portable c89 gcc-ext
// c-note: the packed attribute is dropped (no layout is
// c-note: observed); typedef struct s becomes Packed2 and the
// c-note: global t becomes t_g, written in unsafe.
struct Packed2 {
    a: c_ushort,
    b: c_ulong
}
var t_g: Packed2 = Packed2 { a: 0, b: 0 };
fn main() -> i32 {
    unsafe {
        t_g.b = 0 as c_ulong;
    }
    return 0;
}
