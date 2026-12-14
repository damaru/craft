// source: refs/rust/src/llvm-project/clang/test/Sema/stmtexprs.c
// tags: sema
// review: ok
// c-note: upstream is a tiny -verify file for GNU statement
// expressions inside __builtin_assume: `({1;})` (no side-effect
// warning), `({ if(i){(void)0;}; 42; })` (no warning), and
// `({ if(i) ({ stmtexpr_fn(); }); 1; })` (expected-warning: assumption
// ignored because it contains potential side-effects). SafeC has no
// statement expressions and no __builtin_assume: each becomes its
// well-formed value encoding keeping shape - the first two are the
// literal values 1 and 42 (the if(i) empty arm contributes nothing),
// the third sequences the stmtexpr_fn() call (kept as a declared stub
// fn returning 0, called for shape) then yields 1, all inside
// stmtexprs(i) returning the last value 1. The side-effect warning
// drops (no diagnostic form). main added (C has none) checking both
// i=0 and i=1 paths of stmtexprs return 1.
fn stmtexpr_fn_se() -> i32 { return 0; }

fn stmtexprs_se(i: i32) -> i32 {
    var v1: i32 = 1;
    if (i != 0) { v1 = 42; }
    if (i != 0) { stmtexpr_fn_se(); }
    return 1;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (stmtexprs_se(0) != 1) { bad += 1; }
    if (stmtexprs_se(1) != 1) { bad += 1; }
    return bad;
}
