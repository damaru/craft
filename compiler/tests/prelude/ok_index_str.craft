// mode: run
// exit: 197
// q: Q106
// str takes an integer key of any integer type and yields u8 (Index and
// IndexRef, language §4.4).
fn main() -> i32 {
    const s: str = "abc";
    const i: usize = 1;
    const k: u8 = 2;
    const c: u8 = s[i];
    const p: ref(u8) = &s[k];
    return c as i32 + *p as i32;
}
