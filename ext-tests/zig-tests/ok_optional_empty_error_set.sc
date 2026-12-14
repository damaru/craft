// source: refs/zig/test/safety/optional_empty_error_set
// tags: portable zig needs-libc
// c-note: unwrapping a null optional empty-error-set panics "attempt to use null value" -> exit(0); helper returns an error code, null flag triggers exit(0), exit(1) otherwise, mirroring the custom panic
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var x_has: i32 = 0;
    var x_val: i32 = 0;
    if (x_has == 0) {
        exit(0);
    }
    var unused: i32 = x_val;
    exit(1);
    return 1;
}
