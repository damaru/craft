// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/sim.c
// tags: portable c89
// c-note: main falls off the end in C, so return 0 is added.
fn main() -> i32 {
    for (var i: i32 = 1; i < 10000; i += 1) {
    }
    return 0;
}