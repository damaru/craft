// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010605-2.c
// tags: portable c89 gcc-ext
// c-note: uu is a type alias for union u, so the self-type casts
// c-note: (union u)/(uu) are identity casts and the assignments are plain;
// c-note: globals are assigned inside unsafe.
union u {
    i: i32,
}
type uu = u;
var a: u = u { i: 0 };
var b: uu = u { i: 0 };
fn foo() -> void {
    unsafe {
        a = b;
        a = b;
        b = a;
        b = a;
    }
}