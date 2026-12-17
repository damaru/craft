// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20081101-1.c
// tags: portable c89
fn foo(i: i32, b: i32) -> i32 {
    var mask: i32 = 0;
    var result: i32 = 0;
    if (b != 0) {
        mask = -1;
    } else {
        mask = 0;
    }
    result = i + 1;
    result = result & mask;
    return result;
}
