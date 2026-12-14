// source: refs/zig/test/safety/optional_unwrap_operator_on_null_pointer
// tags: portable zig needs-libc
// c-note: unwrapping a null optional pointer panics "attempt to use null value" -> exit(0); modelled as a null ptr check, exit(0) on null, exit(1) otherwise, mirroring the custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x: i32 = 0;
    var p: ptr i32 = null;
    if (p == null) {
        exit(0);
    }
    var b: i32 = *p;
    if (b != x) {
        exit(1);
    }
    exit(1);
    return 1;
}
