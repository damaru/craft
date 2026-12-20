// mode: run
// exit: 2
// q: Q94 Q191
// bool satisfies PartialEq/Eq only: `==` works (language §7.1, decision R3-5).
fn main() -> i32 {
    const t: bool = true;
    const f: bool = false;
    if t == f {
        return 1;
    }
    if t != f {
        return 2;
    }
    return 0;
}
