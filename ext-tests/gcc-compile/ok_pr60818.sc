// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr60818.c
// tags: portable c89
// c-note: the two boolean results are converted to i32 before
// c-note: the comparison, which is itself converted to i32 as
// c-note: the C return value.
fn lx(oi: i32, mb: i32) -> i32 {
    var a: bool = oi < mb;
    var b: bool = mb < oi;
    var r: bool = (a as i32) < (b as i32);
    return r as i32;
}
