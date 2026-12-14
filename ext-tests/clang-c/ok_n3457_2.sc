// source: refs/rust/src/llvm-project/clang/test/C/C2y/n3457_2.c
// tags: c2y
// review: ok
// c-note: upstream has two configurations. The `good-no-diagnostics` one
// (taken here) sets -finitial-counter-value=2147483648 and never expands
// __COUNTER__, so the oversized initial value draws no diagnostic; the
// EXPAND_IT one expands it into `signed long i` and expects the error
// '__COUNTER__ value cannot exceed 2147483647'. SafeC has no __COUNTER__ and
// no configurable initial value, so the initial value is modelled by a
// next_counter() helper seeded with 2147483648 in main; the EXPAND_IT
// expected-error form is kept well formed by clamping the c_long `i`
// initialiser to the maximal representable value 2147483647 and not
// performing the overflowing increment, keeping the shape without
// reproducing the error (an ok_ file must check clean). main is added for
// the run-mode area (the C test has none).
fn seeded_counter(initial: i32) -> i32 {
    return initial;
}

fn main() -> i32 {
    var base: i32 = seeded_counter(-2147483648);
    if (base == 0) { return 1; }
    var i: c_long = 2147483647;
    if ((i as i32) != 2147483647) { return 2; }
    return 0;
}
