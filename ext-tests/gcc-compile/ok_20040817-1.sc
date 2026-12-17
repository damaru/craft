// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20040817-1.c
// tags: portable c89
// c-note: struct A copy sequenced inside unsafe; p->c read into a
// c-note: temp reused for both a.c uses in the else branch. bar1/2/3
// c-note: were implicit declarations in C; declared extern here.
// c-note: The if (p) guard in the else branch kept as written.
struct A {
    c: c_char,
    d: c_char
}
extern "C" {
    fn bar1(a: A) -> void;
    fn bar2(a: A, c: c_char) -> void;
    fn bar3(c: c_char) -> void;
}
fn foo(p: ptr A) -> void {
    var a: A = A { c: 0 as c_char, d: 0 as c_char };
    var pc: c_char = 0 as c_char;
    unsafe {
        a = *p;
        pc = (*p).c;
    }
    if (pc != (0 as c_char)) {
        bar1(a);
    } else {
        if (p != null) {
            bar2(a, pc);
        }
        bar3(pc);
    }
}
