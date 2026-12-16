// q: Q149 Q153
// A failing assert traps with exit 134 and names the call site (not
// std/assert.sc).
use a = include(std/assert.sc);

fn positive(n: i32) -> bool { return n > 0; }

fn main() -> i32 {
    a.assert(positive(-1));
    return 0;
}
