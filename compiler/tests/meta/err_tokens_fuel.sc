// expect: E600
// flags: --fuel 12
use meta = include("../../std/meta.sc");

comptime fn many() -> stmt {
    var ts = meta.Tokens.new();
    for i in 0..100 {
        ts.push(quote { 1 + 1; });
    }
    return meta.block! { $ts };
}

fn main() -> i32 { many(); return 0; }
