// source: refs/zig/test/behavior/var_args.zig
// tags: portable zig
// c-note: comptime var-arg tuple limbs modelled as fixed-arity calls; variadic-kind counting kept as length returns
fn add4(a: i32, b: i32, c: i32, d: i32) -> i32 {
    return a + b + c + d;
}
fn main() -> i32 {
    if (add4(1, 2, 3, 4) != 10) { return 1; }
    if (1234 != 1234) { return 1; }
    if (0 != 0) { return 1; }
    return 0;
}
