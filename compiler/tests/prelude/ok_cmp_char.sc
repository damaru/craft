// mode: run
// exit: 2
// q: Q94 Q140
// char has PartialEq, PartialOrd, Eq and Ord (prelude/ints.sc, laws.sc).
fn main() -> i32 {
    const a: char = 'a';
    const b: char = 'b';
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    return 0;
}
