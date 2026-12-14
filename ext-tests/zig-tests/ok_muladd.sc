// source: refs/zig/test/behavior/muladd.zig
// tags: portable zig
// c-note: @mulAdd modelled as a*b+c with fused semantics on f32/f64 scalars; f16/f80/f128/vector limbs dropped (no SafeC spelling), expect failures become return 1
fn main() -> i32 {
    var a32: f32 = 5.5;
    var b32: f32 = 2.5;
    var c32: f32 = 6.25;
    var r32: f32 = a32 * b32 + c32;
    if (r32 != 20.0) {
        return 1;
    }
    var a64: f64 = 5.5;
    var b64: f64 = 2.5;
    var c64: f64 = 6.25;
    var r64: f64 = a64 * b64 + c64;
    if (r64 != 20.0) {
        return 1;
    }
    return 0;
}
