// q: Q152 Q167
// xfail: `$args` in an argument list is E604 "binds a slice value": ct_seq_comma and ct_rest_splice are not wired into quote instantiation
fn add(a: i32, b: i32) -> i32 { return a + b; }

fn @call(f: token, args: ...expr) -> token {
    return quote { $f($args) };
}

fn main() -> i32 {
    return call(add, 1, 2);
}
