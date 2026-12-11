// q: Q58
// xfail: a name written in a quote resolves in the caller scope: the caller's `K: u8` is picked up instead of the definition-site `K: i32`, reporting E300
fn @k() -> token {
    const K: i32 = 1;
    return quote { K };
}

fn main() -> i32 {
    const K: u8 = 2;
    return k();
}
