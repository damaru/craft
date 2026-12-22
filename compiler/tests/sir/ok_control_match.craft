// dump: sir
// q: Q124 Q140
// match: literal, OR-pattern, range and default arms, then a value match on
// Option with a payload binding.
fn classify(n: i32) -> i32 {
    var r: i32 = 0;
    match n {
        0 => { r = 10; }
        1 | 2 => { r = 20; }
        3..=5 => { r = 30; }
        default => { r = 40; }
    }
    return r;
}

fn unwrap(o: Option(i32)) -> i32 {
    const v: i32 = match o {
        Option.Some(x) => x,
        Option.None => 0,
    };
    return v;
}
