// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030418-1.c
// tags: portable c89 gcc-ext
// c-note: the GNU nested function bar is lifted to a top-level
// c-note: bar_lifted taking its captures j and i as parameters
// c-note: (SafeC has no nested functions); it was never called.
extern "C" {
    fn dummy(p: ptr i32) -> i32;
}
fn bar_lifted(j: i32, i: i32) -> void {
    var x: i32 = j;
    var y: i32 = i;
}
fn foo(i: i32) -> void {
    var j: i32 = i;
    dummy((&i) as ptr i32);
}
