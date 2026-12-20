// M7-002: holds(...) in a law proposition requires a bool expression.
// mode: proof
// flags: --require=assumed
// expect: E300 line 7
// q: Q160

law bad_holds(x: i32) -> holds(x) by assume("bad");

fn main() -> i32 { 0 }
