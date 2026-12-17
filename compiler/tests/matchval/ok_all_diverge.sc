// q: Q149
// warn: lint:unreachable_code line 7
// warn: lint:unreachable_code line 14
fn fatal(msg: str) diverges { trap(msg); }

fn from_match(n: i32) -> i32 {
    return match n {
        1 => { fatal("one") }
        default => { unreachable() }
    };
}

fn from_if(c: bool) -> i32 {
    return if c { fatal("yes") } else { trap("no") };
}
