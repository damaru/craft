// expect: E505 line 8
// q: Q94 Q191
// bool has no PartialOrd/Ord and no `<` (generics.md §4, language §7.1,
// decision R3-5).
fn main() -> i32 {
    const t: bool = true;
    const f: bool = false;
    if t < f {
        return 1;
    }
    return 0;
}
