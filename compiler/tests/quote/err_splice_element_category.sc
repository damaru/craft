// q: Q152
// expect: E605 line 10 col 18
struct S { x: i32 }

comptime fn lit(vals: ...expr) -> token {
    return quote { S { $vals } };
}

fn main() -> i32 {
    const s = lit(1);
    return s.x;
}
