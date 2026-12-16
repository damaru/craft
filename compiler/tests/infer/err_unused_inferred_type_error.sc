// expect: E300 line 5 col 14
// ISS-684: an uncalled private inferred fn is fully type-checked.
fn dead(x) {
    const y: i32 = x;
    return x + "bad";
}
fn main() -> i32 { return 0; }
