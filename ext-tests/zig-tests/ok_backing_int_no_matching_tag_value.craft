// source: refs/zig/test/safety/backing_int_no_matching_tag_value
// tags: portable zig needs-libc
// exit: 0
// c-note: invalid enum value panic on @fromBackingInt(3) for enum(u8){a,b,c} kept as range/tag check; exit(0) on that panic, exit(1) otherwise, mirroring custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(a: c_uchar) -> i32 {
    var mx: c_uchar = 2;
    if (a > mx) {
        exit(0);
    }
    return a as i32;
}

fn main() -> i32 {
    var unused: i32 = bar(3);
    exit(1);
    return 1;
}
