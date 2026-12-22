// expect: E617
// flags: --ct-nodes 2
use meta = include("../../std/meta.sc");

comptime fn many() -> stmt {
    var ts = meta.Tokens.new();
    ts.push(quote { 1 + 1; });
    ts.push(quote { 2 + 2; });
    ts.push(quote { 3 + 3; });
    return meta.block! { $ts };
}

fn main() -> i32 { many(); return 0; }
