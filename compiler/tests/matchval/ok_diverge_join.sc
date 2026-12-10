// q: Q83 Q149
fn fatal() diverges { trap("fatal"); }

fn from_if(c: bool) -> i32 {
    return if c { 1 } else { fatal() };
}

fn from_match(n: i32) -> i32 {
    return match n {
        1 => { fatal() }
        default => { 2 }
    };
}
