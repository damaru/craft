// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/bt.c
// tags: portable c89
// c-note: --i used as the loop condition is sequenced (step, then
// c-note: test). main falls off the end in C; return 0 added.
fn main() -> i32 {
    var i: i32 = 1000000;
    while (true) {
        i = i - 1;
        if (i == 0) {
            break;
        }
    }
    return 0;
}
