// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20030323-1.c
// tags: portable c89
// c-note: the switch is sequenced as an if chain because the
// c-note: 0x80000000 case literal trips E313 as a match pattern;
// c-note: 2147483648 is composed as 32768 * 65536.
fn banana(citron: c_long) -> i32 {
    var big: c_long = 32768;
    big = big * 65536;
    if (citron == big) {
        return 1;
    }
    if (citron == 262144) {
        return 1;
    }
    if (citron == 262145) {
        return 1;
    }
    return 0;
}
