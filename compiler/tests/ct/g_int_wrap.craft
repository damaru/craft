// dump: consts
// Arithmetic in compile-time code wraps in its operand type: `255 + 1` in
// u8 is 0 and `200 + 100` is 44.  The operands must carry their width -- a
// `u8` const or an `as u8` cast does, a bare literal is 32-bit signed, so
// passing raw literals to `add` gives a folded 300 that the checker then
// rejects as out of range (E313).
comptime fn add(a: u8, b: u8) -> u8 { return a + b; }
const A: u8 = 255;
const B: u8 = 1;
const W: u8 = add(A, B);
const C: u8 = 200;
const D: u8 = 100;
const M: u8 = C + D;
