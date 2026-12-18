// g_foreach_hand.sc -- the hand-written loop that g_foreach.sc must match.
//
// Port of experiments/prototype/tests/m4/foreach_hand.sc (M2e e31). The list
// variable is named `xs`, not `list`: `list` is a keyword (dynamic list), so
// `list[i]` would parse as a dyn-list literal, not an index.
//
// run: 1
// run: 2
// run: 3
// q: Q48

unsafe fn print_i32(x: i32) -> void;

fn main() -> void {
    const xs: [3]i32 = [1, 2, 3];
    for i in 0..xs.len {
        unsafe { print_i32(xs[i]); }
    }
}
