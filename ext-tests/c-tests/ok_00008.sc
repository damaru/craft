// source: refs/c-testsuite/tests/single-exec/00008.c
// tags: portable c89
// review: ok
// c-note: do-while written as while(true) with a break, since SafeC has no do-while
fn main() -> i32 {
    var x: i32 = 0;
    x = 50;
    while (true) {
        x = x - 1;
        if (!(x != 0)) { break; }
    }
    return x;
}
