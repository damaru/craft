// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr45969-1.c
// tags: portable c89
// c-note: dg option -std=c89 matches the c89 tag and changes nothing
// c-note: else. The uninitialised l is zero-initialised; the &&
// c-note: condition on the float sums is sequenced through a bool.
fn crash() -> void {
    var l: [4]f64 = [0.0, ..];
    var cond: bool = ((l[0 as usize] + l[2 as usize]) != 0.0) && ((l[1 as usize] + l[3 as usize]) != 0.0);
    if (cond) {
    }
}
