// Two `comptime fn`s that are never called: their bodies are parsed and resolved
// (so a name error in them is `err_unrun_ctfn_name.sc`), which is what
// prototype gap 10 asks for, and an unreached `return s;` after an `if`
// that returns is not an error either.
comptime fn helper(n: i32) -> i32 {
    var s: i32 = 0;
    for i in 0..n {
        s = s + i;
    }
    if (s > 10) {
        return 10;
    }
    return s;
}
comptime fn other(n: i32) -> i32 {
    return helper(n) + 1;
}
const X: i32 = 1;
fn main() -> i32 { return 0; }
