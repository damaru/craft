// q: Q152 Q167
// xfail: an all-spliced empty argument list is E604 "binds a slice value"; the empty-group drop rule is unreachable until sequence splices are wired
fn zero() -> i32 { return 7; }

fn @call0(f: token, args: ...expr) -> token {
    return quote { $f($args) };
}

fn main() -> i32 {
    return call0(zero);
}
