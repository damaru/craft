type Int = i32;

fn make_int(v: i32) -> Int {
    return v;
}

pub comptime fn make(x: token) -> token {
    return quote { make_int($x) };
}
