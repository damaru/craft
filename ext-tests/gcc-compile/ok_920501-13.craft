// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920501-13.c
// tags: portable c89 gcc-ext
// c-note: dg -std=gnu89 line dropped. The inline keyword is dropped;
// c-note: the implicit-int definitions fall off the end in C and get
// c-note: return 0.
struct t_s {
    i: i32
}
fn y(u: t_s) -> i32 {
    return 0;
}
fn x() -> i32 {
    var u: t_s = t_s { i: 0 };
    y(u);
    return 0;
}
