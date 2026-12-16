// q: Q146
// dump: consts
// `meta.offset_of` reads the layout model: a plain struct field, a nested
// struct's trailing field, a packed struct, a `comptime fn` parameter, a
// `static_assert` and a direct array length.
use m = include("../../std/meta.sc");

struct Inner { a: u8, b: u32 }
struct Outer { x: u8, inner: Inner, z: u8 }

pragma(packed)
struct Packed { a: u8, b: u32 }

const INNER_B: usize = m.offset_of(Inner, b);
const PACKED_B: usize = m.offset_of(Packed, b);
const OUTER_Z: usize = m.offset_of(Outer, z);
const ARR: [m.offset_of(Inner, b)]u8 = [..];

comptime fn field_off(T: type) -> usize { return m.offset_of(T, b); }
const VIA_CTFN: usize = field_off(Inner);

m.static_assert(m.offset_of(Inner, b) == 4, "Inner.b is 4");
m.static_assert(m.offset_of(Outer, z) == 12, "Outer.z is 12");
m.static_assert(m.offset_of(Packed, b) == 1, "Packed.b is 1");

fn main() -> i32 {
    if !(INNER_B == 4) { return 1; }
    if !(PACKED_B == 1) { return 2; }
    if !(OUTER_Z == 12) { return 3; }
    return VIA_CTFN as i32 - 4;
}
