// expect: E617 line 7
// flags: --ct-nodes 4
// ISS-218: an expansion's emitted syntax nodes are bounded; over the budget is
// E617.
use m = include("../../std/meta.sc");
comptime fn big() -> expr { return quote { 1 + 2 + 3 }; }
const N: i32 = big();

fn main() -> i32 {
    return N;
}
