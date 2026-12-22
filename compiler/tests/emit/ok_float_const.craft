// q: Q155 Q161
// Top-level f32/f64 constants: finite values are spelled as hexadecimal
// literals (`%a`) at their type, and `1.0 / 0.0`, `-1.0 / 0.0`, `0.0 / 0.0`
// fold to infinities and NaN (Q161; the emitter must not emit the division).
const Pi: f64 = 3.5;
const Half: f32 = 1.5;
const Neg: f64 = -2.25;
const Inf: f64 = 1.0 / 0.0;
const NInf: f64 = -1.0 / 0.0;
const Nan: f64 = 0.0 / 0.0;

fn main() -> i32 {
    if ((Pi * 2.0) as i32) != 7 { return 1; }
    if ((Half * 4.0) as i32) != 6 { return 2; }
    if ((Neg * 4.0) as i32) != -9 { return 3; }
    if !(Inf > 1.0e300) { return 4; }
    if !(NInf < -1.0e300) { return 5; }
    if !(Nan != Nan) { return 6; }
    return 0;
}
