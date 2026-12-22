// dump: hir
// SH-C1: a `when` written as a statement of a block expands to the statements
// of its taken branch, so a one-element block becomes a three-statement one.
// The names the branch declares are used after it, so losing any of the three
// is an E200 rather than a silently shorter block, and the dump pins the count
// and the order of the expansion.
const X: i32 = 3;

fn main() -> i32 {
    when (X > 0) {
        const a: i32 = 10;
        const b: i32 = 20;
        const c: i32 = 12;
    }
    return a + b + c - 42;
}
