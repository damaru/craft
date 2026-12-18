// g_foreach.sc -- the foreach example of spec 3.5 as a compile-time function.
//
// Port of experiments/prototype/tests/m4/foreach.sc (M2e e31). The list is an
// array-literal token; `$xs[i]` and `$block(...)` are splices. Two spellings
// differ from the prototype: the length is `.len` (`.length` is not resolved
// by the current checker) and the closure body has no `unsafe { ... }` block
// (an unsafe block is not built into HIR yet, E399); calling the foreign
// function directly is accepted.
//
// run: 1
// run: 2
// run: 3
// q: Q48 Q110 Q113

unsafe fn print_i32(x: i32) -> void;

comptime fn foreach(xs: token, block: token) -> token {
    return quote {
        {
            for i in 0..$xs.len {
                $block($xs[i]);
            }
        }
    };
}

fn main() -> void {
    foreach([1, 2, 3], (item) => { unsafe { print_i32(item); } });
}
