// xfail: ported prototype case; parser gap recorded for the M1c fix batch
fn main() -> i32 {
    const a: i32 = 5s;
    const b: i32 = 'é';
    const c: i32 = '\x41';
    const d: i32 = '\'';
    const e: str = "tab\t \'q\' \"x\" \x7f";
    /* block
       comment */
    var x: u8 = 1;
    x &= 3;
    x |= 4;
    x ^= 1;
    x <<= 2;
    x >>= 1;
    return 0;
}
