// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/961031-1.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((const)) on g is dropped (it does not change
// c-note: the body) and the forward prototype is dropped in favour of
// c-note: the definition. Reading the var global sd is inside unsafe.
struct s {
    d: f64
}
var sd: s = s { d: 0.0 };
fn g() -> s {
    unsafe {
        return sd;
    }
}
fn f() -> void {
    var r: s = g();
}
