// source: refs/zig/test/behavior/export_self_referential_type_info.zig
// tags: portable zig
// c-note: @typeInfo(@This()).struct.is_tuple is false for a file struct, so exported c_int is 0; kept as const 0
const self_referential_type_info: c_int = 0;

fn main() -> i32 {
    if (self_referential_type_info != 0) { return 1; }
    return 0;
}
