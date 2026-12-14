// source: refs/rust/src/llvm-project/clang/test/Parser/pragma-visibility.c
// tags: parser pragma-visibility
// review: ok
// c-note: upstream is -verify parser diagnostics for `#pragma GCC
// visibility` spellings (bad identifier, extra tokens, missing '(' / ')'),
// ending with a valid push(hidden)/pop pair. SafeC has no pragmas, so every
// pragma is dropped and the malformed forms are recorded here only (an ok_
// file must check clean). The valid push/pop shape becomes an i32 depth
// simulation in main: push(hidden) raises depth to 1, pop lowers it to 0.
// main is added for run mode (upstream is -fsyntax-only).
fn main() -> i32 {
    var bad: i32 = 0;
    var depth: i32 = 0;
    depth += 1;
    if (depth != 1) { bad += 1; }
    depth -= 1;
    if (depth != 0) { bad += 1; }
    return bad;
}
