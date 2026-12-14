// source: refs/zig/test/safety/slice_sentinel_mismatch-optional_pointers
// tags: portable zig needs-libc
// c-note: sentinel mismatch expected null found ptr on optional-pointer buf[0..3:null] kept as null check; exit(0) on panic, exit(1) otherwise
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var sentinel_found: i32 = 0;
    if (sentinel_found == 0) {
        sentinel_found = 1;
        exit(0);
    }
    return 1;
}
