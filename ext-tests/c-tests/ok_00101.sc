// source: refs/c-testsuite/tests/single-exec/00101.c
// tags: portable c89
// review: ok
// c-note: do-while(0) with an empty body written as while(true) with a break
fn main() -> i32 {
    var c: i32 = 0;
    c = 0;
    while (true) {
        if (!(0 != 0)) { break; }
    }
    return c;
}
