// source: refs/zig/test/behavior/maximum_minimum.zig
// tags: portable zig
// c-note: @max/@min on scalars modelled as branches (NaN propagates other operand per Zig semantics); vector limbs dropped lanes modelled as scalars where kept, expect failures become return 1
fn max_i32(a: i32, b: i32) -> i32 {
    if (a > b) {
        return a;
    }
    return b;
}

fn min_i32(a: i32, b: i32) -> i32 {
    if (a < b) {
        return a;
    }
    return b;
}

fn max_f32(a: f32, b: f32) -> f32 {
    if (a != a) {
        return b;
    }
    if (b != b) {
        return a;
    }
    if (a > b) {
        return a;
    }
    return b;
}

fn min_f32(a: f32, b: f32) -> f32 {
    if (a != a) {
        return b;
    }
    if (b != b) {
        return a;
    }
    if (a < b) {
        return a;
    }
    return b;
}

fn main() -> i32 {
    var x: i32 = 10;
    var y: f32 = 0.68;
    if (max_i32(0 - 3, x) != 10) {
        return 1;
    }
    if (max_f32(3.2, y) != 3.2) {
        return 1;
    }
    if (min_i32(0 - 3, x) != -3) {
        return 1;
    }
    if (min_f32(3.2, y) != 0.68) {
        return 1;
    }
    return 0;
}
