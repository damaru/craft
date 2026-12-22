// mode: run
// exit: 2
// q: Q94 Q136
// A plain enum compares by variant: the compiler answers PartialEq/Eq for
// every plain enum (generics.md §4, Q136), and `==` lowers through PartialEq.
enum Color { Red, Green, Blue }

fn main() -> i32 {
    const a = Color.Red;
    const b = Color.Blue;
    if a == b {
        return 1;
    }
    if a != b {
        return 2;
    }
    return 0;
}
