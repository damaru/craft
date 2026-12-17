// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/921019-1.c
// tags: portable c89
// c-note: the 1-bit fields are widened to plain i32 fields (only 0
// c-note: is ever assigned, so no layout is observed); the chained
// c-note: assignment p.c = p.n = 0 is sequenced. The anonymous
// c-note: struct is named p_s; the global is read inside unsafe.
struct p_s {
    n: i32,
    c: i32
}
var p: p_s = p_s { n: 0, c: 0 };
fn f() -> void {
    unsafe {
        p.n = 0;
        p.c = 0;
    }
}
