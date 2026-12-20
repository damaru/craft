// Repro: a top-level `const NAME: str = "..."` emits malformed C:
//   static const sc_str X = static const uint8_t data[...] = { ... };
// and the C compiler rejects it (E405). Workaround: byte arrays or local str.
const ALPN: str = "h2";
fn main() -> i32 { return 0; }
