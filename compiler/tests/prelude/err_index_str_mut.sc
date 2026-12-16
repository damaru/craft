// expect: E505 line 13
// q: Q106
// str is a shared view: it satisfies Index and IndexRef, never IndexMut, so a
// constraint IndexMut(str, ...) has no satisfaction (E505; prelude/index.sc).
// (`^s[i]` on a str value itself is M3's E003, "cannot write an element of a
// str", language §4.4.)
fn bump(T: type, s: T, k: usize) -> u8 where IndexMut(T, usize, u8) {
    return unreachable();
}

fn main() -> i32 {
    const s: str = "abc";
    const b: u8 = bump(str, s, 0);
    return b as i32;
}
