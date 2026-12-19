// q: Q123
// Closure literal lowering: plain function value, shared capture, and mutable
// capture (spec/language.md §9.5).
fn main() -> i32 {
    var f0: (i32) -> i32 = (x: i32) -> i32 => x + 1;
    if f0(1) != 2 { return 1; }

    var k: i32 = 10;
    var f1: ref((i32) -> i32) = (x: i32) -> i32 => x + k;
    if f1(5) != 15 { return 2; }

    var acc: i32 = 10;
    var f2: mut((i32) -> i32) = (x: i32) -> i32 => { acc = acc + x; return acc; };
    if f2(7) != 17 { return 3; }
    if acc != 17 { return 4; }
    return 0;
}
