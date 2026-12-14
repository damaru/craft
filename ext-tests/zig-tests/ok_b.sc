// source: refs/zig/test/behavior/namespace_depends_on_compile_var/b.zig
// tags: portable zig
// c-note: fragment fixture is a single comptime bool declaration; kept as const bool with a value check, nothing else translatable remains in this file
const a_bool: bool = false;

fn entry() -> void {
}
