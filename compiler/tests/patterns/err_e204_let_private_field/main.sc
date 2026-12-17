// expect: E204 line 8 col 11
// q: Q38
// A const struct binder outside the declaring unit may name only pub fields,
// the same rule as a match struct pattern (language.md 6.6).
use d = include(dep.sc);

fn read(x: d.S) -> i32 {
    const d.S { secret } = x;
    return secret;
}
