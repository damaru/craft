// source: refs/rust/src/llvm-project/clang/test/Sema/recover-goto.c
// tags: sema parser
// review: ok
// c-note: upstream is ill-formed recovery input: `void a(void) { goto A;`
// with the label A undeclared and the closing brace missing, so clang
// expects an undeclared-label error, a missing-} error and a note pointing
// at the opening brace. SafeC has no goto, and an ok_ file must check and
// run, so the shape is kept well formed: the goto to the nonexistent label
// becomes a labelled loop entered once (`break` leaves it, the forward jump
// goto would have taken), and the missing brace is present. fn main added
// (the C test has none) by calling a() once; a() initially in the C file
// would not terminate (a forward goto with no matching label would loop),
// so the loop is bounded by the labelled break on the first pass.
// `void a(void)` becomes `fn a() -> void`.
fn a() -> void {
    var took: i32 = 0;
    gotoA: while (1 == 1) {
        took += 1;
        if (took >= 1) {
            break gotoA;
        }
    }
    return;
}

fn main() -> i32 {
    a();
    return 0;
}
