// source: refs/zig/test/errors/invalid_float_literal
// tags: portable zig
// c-note: .20 parsed as field access in Zig error; modelled as valid float addition 0.0 + 0.20 < 1.0 check
fn main() -> i32 {
    var bad: f32 = 0.0;
    bad = bad + 0.20;
    if (bad < 1.0) { return 0; }
    return 1;
}
