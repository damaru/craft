// mode: run
// exit: 10
// ISS-661 (secondary): a value `match` in compile-time code failed E601
// ("expression kind 29 is not supported").  It now selects the first arm
// whose pattern matches (and whose guard holds) and yields that arm's
// value: f(1) = 10.
comptime fn f(x: i32) -> i32 {
    return match x {
        1 => 10,
        _ => 20
    };
}

const N: i32 = f(1);

fn main() -> i32 { return N; }
