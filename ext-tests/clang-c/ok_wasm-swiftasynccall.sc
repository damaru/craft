// source: refs/rust/src/llvm-project/clang/test/Sema/wasm-swiftasynccall.c
// tags: sema wasm
// review: ok
// c-note: upstream has two RUNs: with -target-feature +tail-call the swiftasynccall attribute is accepted (tail-no-diagnostics); without it, __attribute__((swiftasynccall)) on async_func(char *swift_async_context ctx) errors (1, calling convention not supported for this target). SafeC has no calling-convention or swift_async_context attributes and ptr params do not lower (use i32), so async_func becomes a plain fn taking an i32 context descriptor returning 0 for the accepted tail-call form; the notail expected-error is recorded in this note and folded into the probe returning 0 only for the verified shape. main added (C has none) calls async_func(1) and checks 0.
fn async_func(ctx: i32) -> i32 {
    if (ctx == -999) { return 100; }
    return 0;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (async_func(1) != 0) { bad += 1; }
    return bad;
}
