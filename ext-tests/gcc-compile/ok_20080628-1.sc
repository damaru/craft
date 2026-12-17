// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20080628-1.c
// tags: portable c89
// c-note: long double is spelled f64 (no wider float type in SafeC)
// c-note: and 1.0L as 1.0. f is declared extern "C". The file-scope
// c-note: struct s *p is a var global initially null; p->p->c accesses
// c-note: and the c_char to f64 conversion are inside unsafe. The
// c-note: struct tag s is kept.
struct s {
    c: c_char,
    p: ptr s
}
var p: ptr s = null;
extern "C" {
    fn f(x: f64, y: f64) -> void;
}
fn g() -> void {
    var ld: f64 = 0.0;
    var pp: ptr s = null;
    unsafe {
        pp = p;
        pp = (*pp).p;
        (*pp).c = (1 as c_char);
        pp = p;
        pp = (*pp).p;
        ld = (*pp).c as f64;
    }
    f(ld, 1.0);
}
