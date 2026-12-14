// source: refs/rust/src/llvm-project/clang/test/Parser/crash-report.c
// tags: parser
// review: ok
// c-note: upstream contains no code at all: a line-spliced
// `#pragma clang __debug crash` (the token `pragma` is split across lines
// with a backslash) and a FileCheck expecting the crash report to print
// the split spelling `prag\` / `ma`. There is no pragma or crash-debug
// directive in SafeC, so the pragma is dropped and represented by a stub
// fn pragma_clang_debug_crash() -> i32 returning 6, the length of the
// spliced token `pragma` the CHECK lines verify. main is added (C test
// has none) and checks that return value.
fn pragma_clang_debug_crash() -> i32 {
    return 6;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (pragma_clang_debug_crash() != 6) { bad += 1; }
    return bad;
}
