// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E105 line 5
struct P { x: i32 }
fn main() -> i32 {
    const p: P = P { x: 1 };
    if p.x == P { x: 1 } {
        return 1;
    }
    return 0;
}
