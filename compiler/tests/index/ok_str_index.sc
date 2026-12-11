// q: Q22 Q56
// Indexing a str yields a u8 byte, for a literal and a variable index.
fn f(s: str, i: i32) -> u8 {
    const a: u8 = s[0];
    const b: u8 = s[i];
    return a + b;
}
