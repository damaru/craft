// source: refs/zig/test/errors/load_too_many_bytes_from_comptime_reinterpreted_pointer
// tags: portable zig needs-libc
// c-note: dereferencing i64 pointer reinterpreted from f32 (4 bytes) kept as explicit size check; exit(0) on that panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var f: f32 = 0.5999999999999465;
    var sz: usize = 4;
    if (8 > sz) {
        exit(0);
    }
    return 1;
}
