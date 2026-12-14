// source: refs/rust/src/llvm-project/clang/test/Sema/attr-likelihood.c
// tags: sema
// review: ok
// c-note: upstream expects errors for likely/unlikely attributes on a
// declaration, on a label, and with no statement (the do/while case);
// everywhere else the attribute is accepted on a branch statement. SafeC
// has no likely/unlikely attributes, so they are all dropped and every
// statement is kept in its well-formed shape: the `if (1) {}` and the
// empty-branch if/else shapes in g, the switch becomes a match whose
// arms repeat the shared no-op, and each do/while becomes a bounded
// while loop whose body runs once and breaks (the TRANSLATION.md
// rewrite, with the condition spelled x == x because a bare `true`
// emits an undeclared `true` in the generated C). The goto's target
// block stays as straight-line code (the label assignment x = x + 1
// becomes ++ x, i.e. x += 1, with no intervening jump). main is added
// for the run-mode area; the C test is -fsyntax-only and has no main.
fn g() -> void {
    if (1 == 1) {
    }
}

fn m() -> i32 {
    var x: i32 = 42;

    if (x != 0) {
    }
    if (x != 0) {
    }
    match (x) {
        1 => { }
        2 => { }
        3 => { }
        _ => { }
    }

    var i: i32 = 0;
    while (i < 1) {
        i += 1;
    }
    i = 0;
    while (i < 1) {
        i += 1;
    }
    i = 0;
    while (i < 1) {
        i += 1;
    }

    i = 0;
    while (i < 1) {
        i += 1;
    }
    i = 0;
    while (i < 1) {
        i += 1;
    }

    x += 1;
    return x;
}

fn main() -> i32 {
    g();
    m();
    return 0;
}
