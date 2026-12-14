// source: refs/rust/src/llvm-project/clang/test/Sema/attr-minsize.c
// tags: sema
// review: fixed E401 migration: 2 accesses wrapped in the statement form `unsafe { ... }`; var global `var1` kept mutable
// c-note: Upstream accepts __minsize__ on the function foo and errors
// on the variable var1 (only applies to functions and Objective-C
// methods). SafeC has no minsize attribute, so the rule is encoded as
// minsize_ok(is_fn) -> 1 for a function, 0 otherwise; foo is kept as a
// plain stub and var1 as an ordinary int variable. main added.
fn minsize_ok(is_fn: i32) -> i32 {
    if (is_fn == 1) { return 1; }
    return 0;
}

fn foo() -> i32 { return 0; }

var var1: i32 = 0;

fn main() -> i32 {
    var bad: i32 = 0;
    if (minsize_ok(1) != 1) { bad += 1; }
    if (minsize_ok(0) != 0) { bad += 1; }
    if (foo() != 0) { bad += 1; }
    unsafe { var1 = 5; }
    unsafe { if (var1 != 5) { bad += 1;  }}
    return bad;
}
