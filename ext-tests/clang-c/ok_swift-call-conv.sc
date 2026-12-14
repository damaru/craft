// source: refs/rust/src/llvm-project/clang/test/Sema/swift-call-conv.c
// tags: sema
// review: ok
// c-note: upstream declares two functions with __attribute__((__swiftcall__))
// / (__swiftasynccall__) across four triples (windows msvc + riscv); the
// only check is that the attribute is accepted (or warned about on riscv).
// SafeC has no calling-convention attributes, so both functions are plain
// definitions returning i32 (void results modelled as 0) called from main,
// which is added for run mode (the C test has no main).
fn f() -> i32 {
    return 0;
}

fn g() -> i32 {
    return 0;
}

fn main() -> i32 {
    if (f() != 0) { return 1; }
    if (g() != 0) { return 1; }
    return 0;
}
