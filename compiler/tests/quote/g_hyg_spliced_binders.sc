// q: Q113 Q152
// xfail: a splice in a binder position does not parse: the quote body `($n) => ...` is rejected with E605 before instantiation
fn @mk(n: token) -> token {
    return quote {
        (($n) => { $n + 1 })(41)
    };
}

fn main() -> i32 {
    return mk(item);
}
