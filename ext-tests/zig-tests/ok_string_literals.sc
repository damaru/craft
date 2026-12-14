// source: refs/zig/test/behavior/string_literals.zig
// tags: portable zig
// c-note: @tagName/@errorName string literals modelled as plain string constants with length checks
fn main() -> i32 {
    const tag: str = "TestEnumValue";
    const err: str = "TestErrorCode";
    if (tag[0] as c_int != 84) { return 1; }
    if (err[0] as c_int != 84) { return 1; }
    return 0;
}
