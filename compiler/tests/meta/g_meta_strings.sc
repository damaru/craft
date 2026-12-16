// q: Q168
// dump: consts
// The compile-time string facility of spec/lib/meta.md §5.7: to_text, to_hex,
// bytes and from_bytes (ISS-658), including the bytes round-trip.
use m = include("../../std/meta.sc");

const T_INT: str = m.to_text(-255 as i32);
const T_BOOL: str = m.to_text(true);
const T_CHAR: str = m.to_text('A');
const H_POS: str = m.to_hex(255 as i32);
const H_ZERO: str = m.to_hex(0 as i32);
const H_NEG: str = m.to_hex(-16 as i32);
const BYTES: [3]u8 = m.bytes("abc");
const ROUND: str = m.from_bytes(m.bytes("roundtrip"));
m.static_assert(m.from_bytes(m.bytes("same")) == "same", "from_bytes(bytes(s)) == s");
fn main() -> i32 { return ROUND.len as i32 - 9; }
