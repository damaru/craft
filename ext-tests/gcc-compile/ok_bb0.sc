// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bb0.c
// tags: portable c89
// c-note: implicit-int K&R definition becomes a typed i32 function
// c-note: returning 1/0 for the boolean result. 0xfff000 is written
// c-note: in decimal (16744448).
fn foo(a: i32) -> i32 {
    if ((a & 16744448) != 0) {
        return 1;
    }
    return 0;
}
