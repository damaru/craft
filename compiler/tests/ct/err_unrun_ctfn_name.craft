// expect: E200 line 7
// Prototype gap 10: a `comptime fn` that is never called still has its body
// resolved, so an unresolved name in it is E200.  (The body is not
// typed: `n + true` in an unrun body is accepted, because a `comptime fn` body is
// interpreted and never typed.  Recorded in the commit message.)
comptime fn helper(n: i32) -> i32 {
    return nope + 1;
}
fn main() -> i32 { return 0; }
