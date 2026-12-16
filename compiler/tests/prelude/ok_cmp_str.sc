// q: Q94 Q140
// `==` and `<` on str: bytewise content equality and order (language §4.4).
fn cmp(a: str, b: str) -> i32 {
    if a == b {
        return 1;
    }
    if a < b {
        return 2;
    }
    if a <= b {
        return 3;
    }
    return 0;
}

fn main() -> i32 {
    return cmp("ab", "ab") - 1;
}
