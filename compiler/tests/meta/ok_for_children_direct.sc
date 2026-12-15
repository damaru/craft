// mode: run
// exit: 3
// ISS-661: `for c in meta.children(t)` over the []token slice ran zero
// iterations silently while `cs.len`/`cs[i]` walked fine.  The compile-time
// `for` accepted only CV_ARRAY iterables; children() yields a CV_SLICE.
use m = include("../../std/meta.sc");

comptime fn count(t: token) -> i32 {
    var n: i32 = 0;
    for c in m.children(t) { n = n + 1; }
    return n;
}

const N: i32 = count(quote { 1 + 2 });

fn main() -> i32 { return N; }
