// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/const.c
// tags: portable c89
// c-note: main(a) has an implicit-int parameter, spelled i32 here.
// c-note: ~0 - 240 is -241 on i32.
fn main(a: i32) -> i32 {
    return a + ((~0) - 240);
}
