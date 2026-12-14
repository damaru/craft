// source: refs/zig/test/behavior/inline_switch.zig
// tags: portable zig
// c-note: inline prongs/captures/@TypeOf checks have no SafeC spelling; runtime dispatch on x=0, a=E.a, bool false kept as match/if checks
enum E { a, b, c, d }
fn main() -> i32 {
    var x: usize = 0;
    match (x) {
        10 => { return 1; }
        11 => { return 1; }
        default => { }
    }
    var y: usize = 0;
    if (y > 25) { return 1; }
    var e: E = E.a;
    match (e) {
        E.a => { }
        E.b => { return 1; }
        E.c => { return 1; }
        E.d => { return 1; }
    }
    var b: bool = false;
    if (b) { return 1; }
    var a: c_uchar = 0;
    match (a) {
        1 => { return 1; }
        125 => { return 1; }
        default => { }
    }
    var u2: c_uchar = 0;
    if (u2 > 3) { return 1; }
    return 0;
}
