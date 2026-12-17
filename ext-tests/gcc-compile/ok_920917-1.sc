// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920917-1.c
// tags: portable c89 gcc-ext
// c-note: inline is dropped (plain fn). The empty switch cases become
// c-note: empty match arms (fall-through to the end of the switch is
// c-note: just the arm). sizeof("xxxxxx") is 7 including the null
// c-note: terminator, spelled as the literal. Implicit-int return of
// c-note: g becomes void; the f result is discarded as in C.
fn f(x: i32) -> i32 {
    match (x) {
        6 | 4 | 3 | 1 => { }
        default => { }
    }
    return x;
}
fn g() -> void {
    var n: i32 = 7;
    f(n);
}
