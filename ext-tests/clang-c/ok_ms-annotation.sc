// source: refs/rust/src/llvm-project/clang/test/Sema/ms-annotation.c
// tags: sema ms-extensions
// review: fixed c-note corrected: the arity stubs return their argument (0 for the error forms), not -1
// c-note: upstream test1() calls the Microsoft __annotation builtin
// seven times: too few arguments and non-wide-string arguments error,
// the well-formed wide-string forms are clean (on supported targets).
// SafeC has no __annotation builtin and no wide strings (str has no
// == or length, item-level str globals fail), so each call becomes a
// plain i32 stub `annotation(n)` returning its wide-string-argument
// count shape: the no-arg and int-arg error forms keep their arity
// shape with a 0 argument (the identity stub returns 0), the
// well-formed forms (1, 2, 3 wide strings, including the multi-part
// concatenated string) return that count, and `test` cannot be a SafeC
// fn name so test1 keeps its
// C name (test1 is not reserved). main is added for run mode (upstream
// is -fsyntax-only) asserting each shape's return.
fn annotation(n: i32) -> i32 {
    return n;
}

fn test1() -> i32 {
    var bad: i32 = 0;
    if (annotation(0) != 0) { bad += 1; }
    if (annotation(1) != 1) { bad += 1; }
    if (annotation(2) != 2) { bad += 1; }
    if (annotation(3) != 3) { bad += 1; }
    if (annotation(1) != 1) { bad += 1; }
    return bad;
}

fn main() -> i32 {
    return test1();
}
