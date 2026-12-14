// source: refs/zig/test/behavior/import/a_namespace.zig
// tags: portable zig
// c-note: imported namespace file only; foo() kept as plain fn, @import namespace has no SafeC spelling
fn foo() -> i32 {
    return 1234;
}

fn main() -> i32 {
    if (foo() == 1234) {
        return 0;
    }
    return 1;
}
