// The taken branch is the one that runs, and the untaken branch of the second
// `when` is not interpreted either: its `error(...)` would be E601 if it
// were.  Laziness here is the build-time selection of the branch, not a
// run-time `if`.
comptime fn pick(n: i32) -> i32 {
    when (true) {
        return n * 2;
    }
    when (false) {
        return error("the untaken branch is not evaluated");
    }
    return 0;
}
const A: i32 = pick(21);
fn main() -> i32 { return 0; }
