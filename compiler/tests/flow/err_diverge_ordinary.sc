// q: Q149 Q83
// spec/language.md §8.2: "A function whose body always traps but is not marked
// `diverges` still has its declared result type and is an ordinary function."
// So a call to `ordinary()` is not a diverging call, and a value block whose
// last statement is one still needs a tail expression.  This pins the
// negative side of ok_diverge_call_tail.sc: only a call of `trap`,
// `unreachable`, `longjmp` or a `diverges` function ends the path.
// expect: E300 line 12
// expect: E300 line 17
fn ordinary() -> void { trap("x"); }

fn direct() -> i32 {
    ordinary();
}

fn arm(n: i32) -> i32 {
    const r: i32 = match n { 0 => { trap("x"); } default => { ordinary(); } };
    return r;
}
