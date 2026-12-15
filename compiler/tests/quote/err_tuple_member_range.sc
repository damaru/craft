// q: Q44
// A tuple field past the end is a clear E601 naming the field and the
// length; the checker does not type a `comptime fn` body, so this read reaches the
// evaluator and must not crash (ISS-144 item 3).
// expect: E601 line 7
comptime fn bad(t: (i32, i32)) -> token {
    const v: i32 = t.5;
    return quote { $v };
}
fn main() -> i32 { return bad((1, 2)); }
