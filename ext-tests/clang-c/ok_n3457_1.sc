// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3457_1.c
// tags: c2y
// review: fixed counter_value stays var, its read and increment wrapped in unsafe (ISS-173)
// c-note: upstream runs with -finitial-counter-value=2147483646: the first
// two __COUNTER__ expansions (2147483646, then the maximal signed-long value
// 2147483647) are fine, and the third expansion into `signed long i` is an
// expected-error because the value would exceed 2147483647. SafeC has no
// __COUNTER__ and no configurable initial value, so the counter is a plain
// i32 global initialised to 2147483646 plus next_counter() calls in main; the
// c_long `i` initialiser the overflow produces is kept well formed at the
// maximal representable value 2147483647 (the increment is not performed,
// mirroring the upstream constraint violation being rejected) and the
// expected-error itself is not reproduced because an ok_ file must check
// clean. main is added for the run-mode area (the C test has none).
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
var counter_value: i32 = 2147483646;

fn next_counter() -> i32 {
    var v: i32 = 0;
    unsafe {
        v = counter_value;
        counter_value += 1;
    }
    return v;
}

fn main() -> i32 {
    if (next_counter() != 2147483646) { return 1; }
    if (next_counter() != 2147483647) { return 2; }
    var i: c_long = 2147483647;
    if ((i as i32) != 2147483647) { return 3; }
    return 0;
}
