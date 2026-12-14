// source: refs/rust/src/llvm-project/clang/test/C/C23/n2508.c
// tags: conformance c23
// review: ok
// c-note: upstream is -verify (c23 clean; pedantic/compat warnings only for
// the pre-C23 runs) for N2508 free positioning of labels: a label at the end
// of a compound statement (incl. before a switch's closing brace, several
// labels on one line, and a trailing label before the function's closing
// brace) and a label followed by a declaration / _Static_assert. SafeC has
// no bare goto labels (labels only prefix loops for break/continue), so the
// label-at-end positions are dropped as meaningless no-ops keeping the
// compound/switch shapes, the multiple-labels line drops to empty blocks
// with a dummy counter, and the label-then-declaration / label-then-
// _Static_assert(1,"") sites become plain sequenced declarations and a
// passing 1==1 check. `test` is renamed test2508 (`test` is reserved).
// main is added (C test has none) and drives both functions, checking the
// switch arm and the counter.
fn test2508() -> i32 {
    var r: i32 = 0;
    {
        r += 1;
    }
    match (1) {
        1 => { r += 10; }
        default => { r += 100; }
    }
    {
        r += 2;
    }
    return r;
}

fn test_labels2508() -> i32 {
    var i: i32 = 0;
    var r: i32 = 0;
    match (i) {
        1 => {
            if ((1 == 1) != (1 == 1)) { r += 1; }
        }
        default => {
            if ((1 == 1) != (1 == 1)) { r += 1; }
        }
    }
    return r + i;
}

fn main() -> i32 {
    var bad: i32 = 0;
    if (test2508() != 13) { bad += 1; }
    if (test_labels2508() != 0) { bad += 1; }
    return bad;
}
