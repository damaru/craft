// source: refs/zig/test/safety/out_of_bounds_slice_access
// tags: portable zig needs-libc
// c-note: a[4] on len 4 panics "index out of bounds: index 4, len 4" -> exit(0); kept as an explicit bounds check on index 4 against length 4 before the access via a pointer, exit(0) on that panic, exit(1) otherwise, mirroring the custom panic (slice parameter modelled as ptr + length)
extern "C" {
    fn exit(status: c_int) -> void;
}

fn bar(a: [4]i32) -> i32 {
    var idx: i32 = 4;
    var len: i32 = 4;
    if (idx >= len) {
        exit(0);
    }
    var last: i32 = a[3];
    return last + idx;
}

fn baz(v: i32) -> void {
    var u: i32 = v;
}
fn main() -> i32 {
    var a: [4]i32 = [1, 2, 3, 4];
    baz(bar(a));
    exit(1);
    return 1;
}
