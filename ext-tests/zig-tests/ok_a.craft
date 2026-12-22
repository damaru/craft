// source: refs/zig/test/behavior/namespace_depends_on_compile_var/a.zig
// tags: portable zig
// c-note: imported namespace file only; a_bool=true kept as const, namespace selection via compile-var is Zig-only
const a_bool: bool = true;

fn main() -> i32 {
    if (a_bool) {
        return 0;
    }
    return 1;
}
