// source: refs/rust/src/llvm-project/clang/test/Sema/attr-availability-visionos.c
// tags: sema
// review: ok
// c-note: upstream runs -triple arm64-apple-xros1 -fapplication-extension
// with -verify: calls to the three unavailable functions are errors, calls
// to visionos_introduced_1_1 are warnings (not guarded, or guarded by the
// wrong platform iOS / unrecognized xrOS / xros_app_extension; only
// __builtin_available(visionOS 1.1, *) guards it), and xros /
// xros_app_extension as availability platforms are unknown-platform
// warnings. SafeC has no availability attribute or __builtin_available, so
// the functions are plain fns, the three unavailable calls are dropped from
// use(), the warning-only/guarded calls are kept as plain calls, and both
// __builtin_available conditions are dropped (the calls they guarded stay
// unconditional). main is added for run mode; the C test has none.
fn xros_unavail() -> void {
}

fn xros_ext_unavail() -> void {
}

fn visionos_ext_unavail() -> void {
}

fn use_visionos() -> void {
}

fn visionos_introduced_1() -> void {
}

fn visionos_introduced_1_1() -> void {
}

fn use2() -> void {
    visionos_introduced_1_1();
    visionos_introduced_1_1();
    visionos_introduced_1_1();
    visionos_introduced_1_1();
    visionos_introduced_1();
    visionos_introduced_1_1();
}

fn main() -> i32 {
    use_visionos();
    use2();
    return 0;
}
