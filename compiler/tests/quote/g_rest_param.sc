// q: Q167
// xfail: a rest slice cannot be spliced: `$args` in the call is E604 "binds a slice value"; ct_rest_splice and ct_seq_comma are not wired into instantiation
fn add(a: i32, b: i32) -> i32 { return a + b; }

fn @callall(args: ...expr) -> token {
    return quote { add($args) };
}

fn main() -> i32 {
    return callall(1, 2);
}
