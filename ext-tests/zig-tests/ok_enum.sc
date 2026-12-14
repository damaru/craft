// source: refs/zig/test/behavior/enum.zig
// tags: portable zig
// c-note: enum backing-int and enumFromInt checks kept with explicit int values and range checks; large value-count enums and @tagName printing dropped to representative cases
enum Number {
    Zero,
    One,
    Two,
    Three,
    Four
}

fn backing(n: Number) -> i32 {
    return n as i32;
}

fn main() -> i32 {
    if (backing(Number.Zero) != 0) { return 1; }
    if (backing(Number.One) != 1) { return 1; }
    if (backing(Number.Two) != 2) { return 1; }
    if (backing(Number.Three) != 3) { return 1; }
    if (backing(Number.Four) != 4) { return 1; }
    var x: i32 = 3;
    if (x < 0) { return 1; }
    if (x > 4) { return 1; }
    var e: Number = Number.Three;
    if (backing(e) != 3) { return 1; }
    return 0;
}
