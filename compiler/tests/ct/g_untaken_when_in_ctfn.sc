// A `when` inside a `comptime fn` body is expanded when the body is built, and its
// untaken branch is not resolved, so `nope` costs nothing.  Deviation from
// d43's `leaves` pattern: the condition must be self-contained.  A
// condition that depends on a parameter (`when (n > 0)`) is E511 'n has no
// compile-time value', because the body is expanded before the interpreter
// has bound the parameter -- see the commit message.
comptime fn pick(n: i32) -> i32 {
    when (false) {
        return nope;
    }
    return n + 1;
}
const A: i32 = pick(5);
fn main() -> i32 { return 0; }
