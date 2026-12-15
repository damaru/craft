// q: Q168 Q145
// flags: -I compiler/std -I std
// A const initialised from embed() is materialised to HX_CTBYTES; the
// compile-time evaluator must hand the bytes back rather than report
// "expression kind 35 is not supported in compile-time code yet".
use meta = include(meta.sc);

const DATA: []u8 = meta.embed("payload.txt");

fn main() -> i32 {
    return DATA[0] as i32;
}
