// q: SY-H6 -- an array-of-arrays type is still a type argument
fn consume(t: [2][3]u8) -> u8 { return t[0][0]; }
fn main() -> u8 {
    const a: [2][3]u8 = [[1, 2, 3], [4, 5, 6]];
    return consume(a);
}
