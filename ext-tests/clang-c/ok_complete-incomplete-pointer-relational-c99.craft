// source: refs/rust/src/llvm-project/clang/test/Sema/complete-incomplete-pointer-relational-c99.c
// tags: sema c99 c89
// review: fixed the stale "item-level arrays replaced by consts" note (none exist, the arrays are dropped)
// c-note: upstream expects 4 warnings comparing &incomplete (int (*)[]) with
// &complete (int (*)[6]) relationally pre-C11, none for ==/!=. Local/global
// ptr do not lower, and null to a ptr param does not lower, so pointers are
// modelled as i32 addresses: incomplete defaults to 0 (tentative definition
// assumed one element), complete to a distinct nonzero address. Relational
// operators on i32 keep the C ordering semantics exercised (< <= > >= plus
// == !=). The upstream file-scope arrays `int incomplete[]` and
// `int complete[6]` are dropped (the C takes their addresses, and an
// item-level array with pointer identity does not lower); 0x1000 is an
// arbitrary distinct address. test_comparison... name kept shortened (test is
// reserved only as bare `test`; long name is fine but shortened for line
// length). main added
// (C has none) and checks the comparisons evaluate as C would for these
// addresses: 0<addr, 0<=addr, !(0>addr), !(0>=addr) is false so >= is 0,
// == is 0, != is 1; combined with && as upstream.
fn test_comparison() -> i32 {
    var incomplete: i32 = 0;
    var complete: i32 = 4096;
    var r: i32 = 0;
    if (incomplete < complete) { r += 1; }
    if (incomplete <= complete) { r += 1; }
    if (incomplete > complete) { r += 1; }
    if (incomplete >= complete) { r += 1; }
    if (incomplete == complete) { r += 1; }
    if (incomplete != complete) { r += 1; }
    return r;
}

fn main() -> i32 {
    if (test_comparison() != 3) { return 1; }
    return 0;
}
