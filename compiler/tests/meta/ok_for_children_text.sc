// mode: run
// exit: 7
// ISS-661: each element the `for` yields is the same token `cs[i]` gives, so
// reading its text inside the loop works: `alpha + beta` has children
// alpha, +, beta.  alpha scores 1, beta 2, the `+` 4 -- 7 in all.
// (token_kind is compared against its string spelling; the enum-valued
// form is ISS-660's territory and is deliberately not touched here.)
use m = include("../../std/meta.sc");

comptime fn score(t: token) -> i32 {
    var n: i32 = 0;
    for c in m.children(t) {
        if m.token_kind(c) == "ident" {
            if m.ident_text(c) == "alpha" { n = n + 1; }
            if m.ident_text(c) == "beta" { n = n + 2; }
        }
        if m.token_kind(c) == "punct" {
            if m.text_of(c) == "+" { n = n + 4; }
        }
    }
    return n;
}

const N: i32 = score(quote { alpha + beta });

fn main() -> i32 { return N; }
