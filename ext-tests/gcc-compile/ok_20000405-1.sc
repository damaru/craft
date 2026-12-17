// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000405-1.c
// tags: portable c89
// c-note: static const double bar[1] becomes a var global (float
// c-note: const aggregates are E603); reads are inside unsafe.
var bar: [1]f64 = [0.0];
var j: i32 = 0;
fn foo() -> f64 {
    unsafe {
        return bar[j as usize];
    }
}
