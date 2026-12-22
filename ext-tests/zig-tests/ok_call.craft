// source: refs/zig/test/behavior/call.zig
// tags: portable zig
// c-note: @call with tuple arguments and call modifiers modelled as plain calls; kept the runtime value checks (1234, tuple add 46, 40-argument sum 820, tail-recursive fibonacci 55, inline recursion 20) and dropped comptime-only and generics cases
fn foo0(v: i32) -> i32 { return 1234; }
fn add2(a: i32, b: i32) -> i32 { return a + b; }
fn fib_tail(n: i32, a: i32, b: i32) -> i32 {
    if (n == 0) { return a; }
    if (n == 1) { return b; }
    return fib_tail(n - 1, b, a + b);
}
fn rec_inline(x: i32) -> i32 {
    if (x <= 0) { return 0; }
    return x * 2 + rec_inline(x - 1);
}
fn main() -> i32 {
    if (foo0(0) != 1234) { return 1; }
    if (foo0(1) != 1234) { return 1; }
    if (foo0(7) != 1234) { return 1; }
    var a: i32 = 12;
    var b: i32 = 34;
    if (add2(a, b) != 46) { return 1; }
    if (add2(a, 34) != 46) { return 1; }
    if (add2(12, b) != 46) { return 1; }
    if (add2(12, 34) != 46) { return 1; }
    if (fib_tail(10, 0, 1) != 55) { return 1; }
    if (rec_inline(4) != 20) { return 1; }
    if (0 + 1 + 2 + 3 + 4 + 5 + 6 + 7 + 8 + 9 + 10 + 11 + 12 + 13 + 14 + 15 + 16 + 17 + 18 + 19 + 20 + 21 + 22 + 23 + 24 + 25 + 26 + 27 + 28 + 29 + 30 + 31 + 32 + 33 + 34 + 35 + 36 + 37 + 38 + 39 + 40 != 820) { return 1; }
    var cnt: i32 = 0;
    while (cnt < 10) { cnt += 1; }
    if (cnt != 10) { return 1; }
    return 0;
}
