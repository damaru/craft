// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/931018-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU statement expression is unwrapped; the anonymous
// c-note: local union is named and moved to file scope. The union
// c-note: write/read and the dereference of bs are inside unsafe.
struct T {
    a: i32,
    b: i32
}
union tu_u {
    s: T,
    l: c_longlong
}
fn f(bs: ptr T) -> void {
    var x: c_longlong = 0;
    var u: tu_u = tu_u { s: T { a: 0, b: 0 } };
    unsafe {
        u.s = *bs;
        x = u.l;
    }
}
