// source: refs/zig/test/behavior/export_keyword.zig
// tags: portable zig
// c-note: exported fn alias kept as direct call returning 123; VRAM write and bitpack params dropped as having no observable SafeC behaviour here
fn foo_internal() -> u32 {
    return 123;
}

fn main() -> i32 {
    if (foo_internal() != 123) { return 1; }
    return 0;
}
