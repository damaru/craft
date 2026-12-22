// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/200031109-1.c
// tags: portable c89
// c-note: the assignment inside the if condition is sequenced before the
// c-note: test, and the ternary becomes an if expression.
fn t(m: i32) -> i32 {
    var value: i32 = 0;
    value = if (m != 0) { 1 } else { 2 };
    if (value == 0) {
        value = 0;
    }
    return value;
}