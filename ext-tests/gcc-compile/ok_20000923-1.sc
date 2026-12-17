// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20000923-1.c
// tags: portable c89 gcc-ext
// c-note: the empty asm("" ::: "memory") barrier is dropped. The array
// c-note: lengths use the item consts a and b.
const a: i32 = 3;
const b: i32 = 50;
fn foo() -> void {
    var x: [a][b]c_long = [[0, ..], [0, ..], [0, ..]];
}
