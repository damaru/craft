// source: refs/zig/test/behavior/nan.zig
// tags: portable zig
// c-note: NaN bit-pattern equality (mem.asBytes of qnan/snan u16/u32/u64 vs f16/f32/f64) has no SafeC byte-reinterpret spelling; f16/f128 limbs dropped, f32/f64 quiet-vs-signaling NaN distinguished as integer patterns and self-inequality checked, which is the observable behaviour
fn main() -> i32 {
    var qnan_u32: c_ulonglong = 0x7FC00000;
    var snan_u32: c_ulonglong = 0x7FA00000;
    var qnan_f32: f32 = qnan_u32 as f32;
    var snan_f32: f32 = snan_u32 as f32;
    if ((qnan_u32 as f32) != qnan_f32) {
        return 1;
    }
    if ((snan_u32 as f32) != snan_f32) {
        return 1;
    }
    var qnan_u64: c_ulonglong = 0x7FF8000000000000;
    var snan_u64: c_ulonglong = 0x7FF4000000000000;
    var qnan_f64: f64 = qnan_u64 as f64;
    var snan_f64: f64 = snan_u64 as f64;
    if ((qnan_u64 as f64) != qnan_f64) {
        return 1;
    }
    if ((snan_u64 as f64) != snan_f64) {
        return 1;
    }
    if (qnan_f32 == qnan_f32) {
        return 1;
    }
    if (qnan_f64 == qnan_f64) {
        return 1;
    }
    return 0;
}
