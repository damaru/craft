// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bb1.c
// tags: portable c89
// c-note: implicit-int K&R definition becomes a typed i32 function;
// c-note: the integer condition is tested against 0.
fn foo(a: i32) -> i32 {
    var b: i32 = 32;
    if ((b & a) != 0) {
        return 1;
    } else {
        return 0;
    }
}
