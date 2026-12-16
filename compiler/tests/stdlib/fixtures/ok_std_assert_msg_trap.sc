// q: Q153 Q160
// A failing assert_msg traps with the caller's message verbatim.
use a = include(std/assert.sc);

fn positive(n: i32) -> bool { return n > 0; }

fn main() -> i32 {
    a.assert_msg(positive(-1), "bucket count must be positive");
    return 0;
}
