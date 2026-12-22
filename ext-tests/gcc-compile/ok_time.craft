// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/time.c
// tags: portable c89
// c-note: the for condition --i is sequenced explicitly (decrement,
// c-note: then test) in a while loop; a return 0 is added at
// c-note: fall-off as in C main.
fn main() -> i32 {
    var i: i32 = 3000000;
    while (true) {
        i -= 1;
        if (i == 0) {
            break;
        }
    }
    return 0;
}
