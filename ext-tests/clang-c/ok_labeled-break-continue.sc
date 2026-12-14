// source: refs/rust/src/llvm-project/clang/test/Parser/labeled-break-continue.c
// tags: parser c2y
// review: fixed while (true) -> while (1 == 1) (ISS-183) and added the missing main; f is not called because upstream's continue loop is intentionally infinite
// c-note: expected-no-diagnostics upstream for the C2y run: named break and
// continue on labelled loops. SafeC has the same labelled break/continue
// feature, so the loops are translated directly (while (1) becomes
// while (1 == 1); upstream's x2 loop never terminates, so main does not call f).
fn f() -> void {
    x1: while (1 == 1) { break x1; }
    x2: while (1 == 1) { continue x2; }
}

fn main() -> i32 {
    return 0;
}
