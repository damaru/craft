// source: refs/zig/test/errors/delete_comptime_decls
// tags: portable zig needs-libc
// c-note: out-of-bounds slice end and reversed slice kept as bounds checks: on violation exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var end6: usize = 6;
    var bound5: usize = 5;
    if (end6 > bound5) {
        exit(0);
    }
    var end5: usize = 5;
    var bound4: usize = 4;
    if (end5 > bound4) {
        exit(0);
    }
    var start3: usize = 3;
    var end2: usize = 2;
    if (start3 > end2) {
        exit(0);
    }
    return 1;
}
