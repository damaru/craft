// mode: run
// exit: 1
// q: Q41 Q82 Q124
// A `return` runs the drops of live owners in every exited scope, inner
// before outer; the shared loan used in the return expression is dead by
// the time those drops run, so the return is accepted.
fn f(n: i32) -> i32 {
    var out: i32 = 0;
    const r: ref(i32) = &out;
    const p: own(i32) = box(n);
    if n > 0 {
        return *r + *p;
    }
    return *r;
}

fn main() -> i32 {
    return f(1);
}
