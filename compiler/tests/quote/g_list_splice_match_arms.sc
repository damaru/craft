// q: Q152
// flags: -I compiler/std -I std
// Arms arrive as the children of an arm-list quote and are spliced in the arm
// position (Option B): the position re-parses the element tokens as arms, so
// `1`, `=>`, `{ 10 }` are one arm and not three elements.  The catch-all makes
// the match exhaustive over a literal scrutinee (a lone `1 => ...` arm is
// E302, and it is E302 whether the arm is written or spliced).
use meta = include(meta.sc);

const ARMS: token = quote {
    1 => { 10 }
    _ => { 0 }
};

comptime fn witharm(m: token) -> token {
    const kids = meta.children(m);
    return quote {
        match 1 { $kids }
    };
}

fn main() -> i32 {
    return witharm(ARMS);
}
