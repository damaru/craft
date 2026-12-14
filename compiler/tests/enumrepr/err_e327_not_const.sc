// expect: E327 line 8
// expect: E401 line 8 col 20
// q: Q200
// The discriminant is a read of a `var` global, which §6.4 allows only in
// `unsafe` (E401, §12.3): both diagnostics are the rule at work, and a
// discriminant is outside any `unsafe` block by construction.
var seed: u8 = 7;
enum Bad: u8 { A = seed, B }
