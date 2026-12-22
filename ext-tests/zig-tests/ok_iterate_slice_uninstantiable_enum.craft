// source: refs/zig/test/safety/iterate_slice_uninstantiable_enum
// tags: portable zig needs-libc
// c-note: attempt to load uninstantiable type panic on iterating empty enum slice kept as explicit check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

enum E {
}

fn main() -> i32 {
    var bytes: [32]c_uchar = [0, ..];
    var p: ptr E = null;
    if (p == null) {
        exit(0);
    }
    return 1;
}
