// dump: hir
// q: Q126
// `x or 0` on Option rewrites to a match over Some and None.
fn g() -> Option(i32) { return Option.Some(2); }

fn f() -> i32 {
    const x: Option(i32) = g();
    const a: i32 = x or 0;
    return a;
}
