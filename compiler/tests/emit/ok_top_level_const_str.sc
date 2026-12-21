// q: Q161
// A top-level `const NAME: str = "..."` emits a static byte array and a
// valid `sc_str` initializer referencing it, not a nested declaration.
const ALPN: str = "h2";

fn main() -> i32 {
    if ALPN.len != 2 { return 1; }
    if ALPN[0] != 0x68 { return 2; }
    if ALPN[1] != 0x32 { return 3; }
    return 0;
}
