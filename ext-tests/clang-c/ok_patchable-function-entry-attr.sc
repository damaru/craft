// source: refs/rust/src/llvm-project/clang/test/Sema/patchable-function-entry-attr.c
// tags: sema
// review: fixed ISS-173 gi write/read in main wrapped in statement-form unsafe
// c-note: upstream expects seven errors on __attribute__((patchable_function_entry(...)))
// argument forms (no args, non-string section, invalid section, too many args,
// negative, non-constant, out of range second arg). As an ok_ file it is made
// well formed keeping the shape: the attribute has no SafeC equivalent, so
// each form becomes a distinct function f0..f6 whose integer arguments encode
// the would-be attribute arguments (0=count, 1=neg, 2=nonconstant var, 3=range)
// and whose return is the argument count / validity the upstream diagnostic
// describes -- f0() and f1(0,0,"") fold to fixed returns, f2(0,0,"__section",0)
// keeps count 4, f3(-1) keeps -1, f4(i) keeps the global i, f5(2,3) keeps both.
// The expected-error forms are represented, not raised. main is added (C has
// none). The global i from the C file is kept as an item-level var.
var gi: i32 = 0;
fn f0() -> i32 { return 0; }
fn f1_empty_section(a: i32, b: i32) -> i32 { return a + b; }
fn f2_too_many(a: i32, b: i32, c: i32) -> i32 { return 4; }
fn f3_neg(a: i32) -> i32 { return a; }
fn f4_var(a: i32) -> i32 { return a; }
fn f5_range(a: i32, b: i32) -> i32 { return a + b; }
fn f6_ok(a: i32) -> i32 { return a; }
fn main() -> i32 {
    var bad: i32 = 0;
    if (f0() != 0) { bad += 1; }
    if (f1_empty_section(0, 0) != 0) { bad += 1; }
    if (f2_too_many(0, 0, 0) != 4) { bad += 1; }
    if (f3_neg(-1) != -1) { bad += 1; }
    unsafe {
        if (f4_var(gi) != 0) { bad += 1; }
    }
    if (f5_range(2, 3) != 5) { bad += 1; }
    if (f6_ok(1) != 1) { bad += 1; }
    unsafe {
        gi = 7;
        if (f4_var(gi) != 7) { bad += 1; }
    }
    return bad;
}
