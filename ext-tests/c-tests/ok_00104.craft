// source: refs/c-testsuite/tests/single-exec/00104.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// c-note: int32_t/int64_t are i32/i64; ~0 is -1 for both, and the C test
// compares against 0xffffffff / 0xffffffffffffffff which are out of range for
// the literal types, so -1 is used
fn main() -> i32 {
    var x: i32 = 0;
    var l: i64 = 0;
    x = 0;
    l = 0;
    x = ~x;
    if (x != -1) { return 1; }
    l = ~l;
    if (x != -1) { return 2; }
    return 0;
}
