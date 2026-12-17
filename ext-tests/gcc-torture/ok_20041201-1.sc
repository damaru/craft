// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20041201-1.c
// tags: portable c89 gcc-ext
// c-note: _Complex char has no SafeC spelling; it becomes struct Ccc
// c-note: { re, im } and the complex literals fill those fields. The
// c-note: parameter of checkScc2 is renamed val (s would shadow the
// c-note: global); reading the global s in main is inside unsafe.
struct Ccc { re: c_char, im: c_char }
struct Scc2 { a: Ccc, b: Ccc }
var s: Scc2 = Scc2 { a: Ccc { re: 1 as c_char, im: 2 as c_char }, b: Ccc { re: 3 as c_char, im: 4 as c_char } };
fn check_scc2(val: Scc2) -> i32 {
    var bad: bool = val.a.re != (1 as c_char) || val.a.im != (2 as c_char) || val.b.re != (3 as c_char) || val.b.im != (4 as c_char);
    return bad as i32;
}
fn main() -> i32 {
    var sv: Scc2 = Scc2 { a: Ccc { re: 0 as c_char, im: 0 as c_char }, b: Ccc { re: 0 as c_char, im: 0 as c_char } };
    unsafe {
        sv = s;
    }
    return check_scc2(sv);
}
