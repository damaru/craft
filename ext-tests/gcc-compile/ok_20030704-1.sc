// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030704-1.c
// tags: portable c89
// c-note: the 1-bit field m becomes a plain i32 field.
struct s_s {
    m: i32
}
fn foo(p: ptr s_s) -> i32 {
    var mv: i32 = 0;
    unsafe {
        mv = (*p).m;
    }
    return (mv == 0) as i32;
}
