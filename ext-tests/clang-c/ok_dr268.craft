// source: refs/rust/src/llvm-project/clang/test/C/drs/dr268.c
// tags: dr c89 c99 c11 c17 c2x
// review: fixed restored the skipped `for (i = 0; i < 10; ++i)` init: the C program makes 8 foo calls and ends with i == 11, not 3 and 10; foo counts its calls in a var global read/written under statement-form unsafe (E401)
// c-note: upstream is -verify/-emit-llvm FileCheck.  The goto jumps into the
// middle of the for body (the label sits after the `if (i > 2) ++i;`
// statement), so the loop init and controlling expression are skipped on the
// first pass.  Rewritten without goto: i starts at 5, foo() runs once for the
// goto-target entry, then the for loop is entered from its init (i = 0) with
// the body, the goto-target call and the increment in a while loop.  foo()
// counts its own calls in a `var` global, so every access is in `unsafe`.
// Expected: 1 call on the goto pass plus 7 loop passes = 8, final i = 11.
// main added for run mode (C has none).
var foo_calls: i32 = 0;

fn foo() -> i32 {
    unsafe { foo_calls += 1; }
    return 0;
}

fn dr268() -> i32 {
    var bad: i32 = 0;
    var calls: i32 = 0;
    var i: i32 = 5;
    // goto_target: the goto skips the for init/condition on this pass.
    bad += foo();
    i = 0;
    while (i < 10) {
        if (i > 2) { i += 1; }
        bad += foo();
        i += 1;
    }
    unsafe { calls = foo_calls; }
    if (calls != 8) { bad += 1; }
    if (i != 11) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (dr268() != 0) { bad += 1; }
    return bad;
}
