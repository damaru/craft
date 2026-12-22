// mode: run
// exit: 30
// ISS-661 (secondary): `match` in compile-time code failed E601 ("statement
// kind 7 is not supported").  The statement match now evaluates its
// HX_MATCH like an expression match: f(1) takes the first arm (10), f(9)
// the wildcard (20) -- 30 in all.
comptime fn f(x: i32) -> i32 {
    var r: i32 = 0;
    match x {
        1 => { r = 10; },
        _ => { r = 20; }
    }
    return r;
}

const N: i32 = f(1);
const M: i32 = f(9);

fn main() -> i32 { return N + M; }
