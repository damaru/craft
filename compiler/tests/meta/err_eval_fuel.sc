// expect: E600 line 9
// flags: --fuel 60
// ISS-218: eval shares the enclosing CtCtx, so a runaway evaluated loop is E600.
use m = include("../../std/meta.sc");

comptime fn spin() -> u32 {
    var s: u32 = 0;
    while (s < 100) {
        s = s + 1;
    }
    return s;
}

comptime fn go() -> u32 { return m.eval(m.parse("spin()", m.Cat.Expr)); }

const N: u32 = go();

fn main() -> i32 {
    return 0;
}
