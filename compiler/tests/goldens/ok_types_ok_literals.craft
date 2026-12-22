// dump: hir
// q: Q83
// Integer and float literals take their type from context, including every
// base, a negative literal that fits exactly, and a duration literal.
const dec: i32 = 42;
const hex: u32 = 0xFF;
const oct: u8 = 0o17;
const bin: u16 = 0b1010_1010;
const neg: i8 = -128;
const dur: u64 = 5s;

fn def() -> i32 {
    const d: i32 = 7;
    const f1: f32 = 0.1;
    const f2: f64 = 2.5e-3;
    return d;
}
