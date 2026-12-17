// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/960221-1.c
// tags: portable c89
// c-note: the compound literal (struct s2){{},0} is spelled out as a
// c-note: zero s2 value. The parameter is renamed ptr to sp (ptr is a
// c-note: SafeC type keyword).
struct s1 {
    f1: i32
}
struct s2 {
    a: s1,
    f2: i32
}
fn foo(sp: ptr s2) -> void {
    unsafe {
        *sp = s2 { a: s1 { f1: 0 }, f2: 0 };
    }
}
