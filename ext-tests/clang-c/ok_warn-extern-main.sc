// source: refs/rust/src/llvm-project/clang/test/Sema/warn-extern-main.c
// tags: sema warn-extern-main
// review: fixed E401 migration: static_val writes and reads wrapped in the statement form unsafe { ... }
// c-note: upstream runs TEST1..TEST9 under -verify: TEST1/TEST2/TEST4 warn
// that a variable named main with external linkage is UB, TEST3/TEST5/
// TEST6/TEST7/TEST8/TEST9 expect no diagnostics (block-scope static/local/
// auto/register main, file-scope static main, freestanding main). An ok_
// file must be well formed, so the warning shapes are dropped: TEST1
// (file-scope `int main;`) and TEST2 (`extern int main;`) would name the
// program entry point as a variable and conflict with main below, and
// TEST4 (block-scope `extern int main;`) cannot be written either. The
// well-formed cases are kept: TEST3 static-in-function, TEST5 plain local,
// TEST7 auto local, TEST8 register local keep a local named main_v (a
// local literally named main shadows the enclosing main item, E201), and
// TEST6 file-scope static becomes a static_val item. TEST9 (freestanding
// `int main;`) is the same file-scope shape as TEST1 and is dropped with
// it. main is added for the run-mode area, calling the kept cases. TEST6's
// file-scope static stays a mutable `var` global (it is assigned), so main
// writes and reads it inside statement-form `unsafe` blocks (ISS-173).
var static_val: i32 = 0;

fn test3() -> i32 {
    var main_v: i32 = 3;
    return main_v;
}

fn test5() -> i32 {
    var main_v: i32 = 5;
    return main_v;
}

fn test7() -> i32 {
    var main_v: i32 = 7;
    return main_v;
}

fn test8() -> i32 {
    var main_v: i32 = 8;
    return main_v;
}

fn main() -> i32 {
    var bad: i32 = 0;
    unsafe { static_val = 6; }
    var sv: i32 = 0;
    unsafe { sv = static_val; }
    if (sv != 6) { bad += 1; }
    if (test3() != 3) { bad += 1; }
    if (test5() != 5) { bad += 1; }
    if (test7() != 7) { bad += 1; }
    if (test8() != 8) { bad += 1; }
    return bad;
}
