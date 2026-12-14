// source: refs/rust/src/llvm-project/clang/test/Sema/ucn-identifiers.c
// tags: sema
// review: ok
// c-note: upstream -verify file: a function named with a UCN
// (\u00FCber) is declared and redeclared with its long form, goodCalls
// calls it through five spellings (UCN, lowercase UCN distinct, raw
// UTF-8, long UCN, braced-\u{FC} and \N{...} extensions) and badCalls
// exercises a double-to-int warning, assigning to the function name,
// and too-many/too-few argument errors. SafeC identifiers here use the
// ASCII spelling `uber` for the UCN name (the distinct lowercase-ucn
// `über` spelling folds to the same fn), the braced/name forms drop to
// the same call, the double argument becomes an i32 (1), the assign-
// to-function and arity error lines are dropped (ok_ must check
// clean), uber returns its argument so main can verify each good call
// site. goodCalls/badCalls become value-returning fns (upstream void)
// with badCalls passing only well-formed calls. main is added
// (upstream has none).
fn uber(v: i32) -> i32 { return v; }
fn goodCalls() -> i32 {
    var n: i32 = 0;
    n += uber(0);
    n += uber(1);
    n += uber(2);
    n += uber(3);
    n += uber(4);
    n += uber(4);
    return n;
}
fn badCalls() -> i32 {
    var n: i32 = 0;
    n += uber(1);
    n += uber(1);
    n += uber(0);
    return n;
}
fn main() -> i32 {
    var bad: i32 = 0;
    if (goodCalls() != 14) { bad += 1; }
    if (badCalls() != 2) { bad += 1; }
    return bad;
}
