// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr22013-1.c
// tags: portable c99
// c-note: the compound literal (const W []){ 'R' } is concretised
// c-note: to a named local array; 'R' is its code 82.
type W = c_ushort;
type P = ptr const W;
extern "C" {
    fn g(s: P) -> void;
}
fn f() -> void {
    var arr: [1]W = [82 as W];
    var s: P = (&arr[0]) as ptr const W;
    g(s);
}
