// xfail: ported prototype case; parser gap recorded for the M1c fix batch
// expect: E100 line 3
fn main() -> i32 {
    const c: i32 = '\u{D800}';
    return 0;
}
