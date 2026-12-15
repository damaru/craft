// mode: run
// exit: 3
// ISS-661: the same walk through a bound local.  `cs.len` and `cs[i]` already
// saw the real length; only the `for` missed it.
use m = include("../../std/meta.sc");

comptime fn count(t: token) -> i32 {
    const cs = m.children(t);
    var n: i32 = 0;
    for c in cs { n = n + 1; }
    return n;
}

const N: i32 = count(quote { 1 + 2 });

fn main() -> i32 { return N; }
