// source: refs/zig/test/behavior/namespace_depends_on_compile_var.zig
// tags: portable zig
// c-note: some_namespace is selected at comptime by builtin.os.tag; on linux it is namespace a.zig with a_bool = true (b.zig false elsewhere), resolved by hand to the linux branch
const a_bool: i32 = 1;

fn main() -> i32 {
    if (a_bool != 0) {
        if (a_bool == 0) {
            return 1;
        }
    } else {
        if (a_bool != 0) {
            return 1;
        }
    }
    return 0;
}
