// source: refs/c-testsuite/tests/single-exec/00126.c
// tags: portable c99
// review: ok
// c-note: C's !x on an int is the predicate x != 0 negated, so it is
// written !(x != 0); its bool result is cast with as to keep C's int 0/1
fn main() -> i32 {
    var x: i32 = 3;
    x = (!(x != 0)) as i32;
    x = (!(x != 0)) as i32;
    x = ~x;
    x = -x;
    if (x != 2) { return 1; }
    return 0;
}
