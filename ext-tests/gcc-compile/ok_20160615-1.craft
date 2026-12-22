// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20160615-1.c
// tags: portable c89
// c-note: a becomes a var global read inside unsafe. bar is an extern
// c-note: "C" declaration; the ternary for b is sequenced through a
// c-note: local.
var a: i32 = 0;
extern "C" {
    fn bar(x: i32, y: c_uint, z: c_uint) -> void;
}
fn foo(x: c_uint) -> void {
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    var b: c_uint = if (av != 0) { x } else { 0 };
    if ((x != (0 as c_uint)) || (b != (0 as c_uint))) {
        bar(0, x, b);
    }
}
