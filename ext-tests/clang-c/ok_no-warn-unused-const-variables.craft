// source: refs/rust/src/llvm-project/clang/test/Sema/no-warn-unused-const-variables.c
// tags: sema
// review: fixed ISS-173 the array global read in main is in a statement-form unsafe block
// c-note: expected-no-diagnostics upstream: a static const array in a header is
// exempt from -Wunused-const-variable. The C file has no function, so the
// translation is the item-level array. It is a `var`, not a `const`: an
// item-level const array initializer is rejected (E601) by the checker. main is
// added for the run-mode area; its read of the `var` global is a
// statement-form `unsafe` block (ISS-173, and ISS-186 blocks the `const`
// spelling).
var unused: [6]i32 = [2, 3, 5, 7, 11, 13];

fn main() -> i32 {
    var v: i32 = 0;
    unsafe { v = unused[5]; }
    return v - 13;
}
