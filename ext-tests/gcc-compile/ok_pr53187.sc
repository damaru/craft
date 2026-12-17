// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr53187.c
// tags: portable c89
// c-note: the bodiless bar prototype becomes an extern "C"
// c-note: declaration; _Bool t becomes bool and the ternary becomes
// c-note: an if expression.
extern "C" {
    fn bar(x: i32) -> void;
}
fn foo(x: i32, y: f64, z: f64) -> void {
    var t: bool = z >= y;
    if ((!t) || (x != 0)) {
        bar(if (t) { 1 } else { 16 });
    }
}
