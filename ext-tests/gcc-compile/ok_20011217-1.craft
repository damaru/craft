// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011217-1.c
// tags: portable c99 gcc-ext
// c-note: the compound literal (pt) { (p) } becomes a struct
// c-note: aggregate; the parameter _p is spelled pin. inline becomes
// c-note: a plain fn; static becomes a plain fn.
struct pt {
    p: c_long
}
fn f(pin: pt) -> pt {
    var p: c_long = pin.p;
    return pt { p: p };
}
fn mmap_mem() -> i32 {
    var p: pt = pt {};
    p = f(p);
    return 0;
}
