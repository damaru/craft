// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3457.c
// tags: c23 c2y
// review: fixed counter_value stays var, its read and increment wrapped in unsafe (ISS-173)
// c-note: upstream checks the __COUNTER__ predefined macro: it starts at 0,
// expands once inside test() (through the CAT token-concatenation macros
// NAME_WITH_COUNTER(test) -> test1, so `int other_test = test1;` is well
// formed), and increments on every mention (the static_asserts pin 2, 3, 4).
// SafeC has no __COUNTER__, no token pasting and no static_assert, so the
// counter becomes a plain global plus a next_counter() helper that returns
// the old value and then increments: the first static_assert is the first
// call, the test1 definition is the second call inside test_fn (renamed
// from test because `test` is reserved in SafeC) with CAT/NAME_WITH_
// COUNTER collapsed to the known expansion `test1`, and the remaining
// static_asserts are the next three calls, all sequenced in main. The
// ext/pre warnings about __COUNTER__ being a C2y extension have no SafeC
// counterpart and are not reproduced. main is added for the run-mode area
// (the C test has none).
// c-note: the item-level var globals are read/written inside statement-form unsafe (ISS-173).
var counter_value: i32 = 0;

fn next_counter() -> i32 {
    var v: i32 = 0;
    unsafe {
        v = counter_value;
        counter_value += 1;
    }
    return v;
}

fn test_fn() -> i32 {
    var test1: i32 = next_counter();
    var other_test: i32 = test1;
    return other_test;
}

fn main() -> i32 {
    if (next_counter() != 0) { return 1; }
    if (test_fn() != 1) { return 2; }
    if (next_counter() != 2) { return 3; }
    if (next_counter() != 3) { return 4; }
    if (next_counter() != 4) { return 5; }
    return 0;
}
