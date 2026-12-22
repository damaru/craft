// source: refs/zig/test/safety/@errorCast_error_not_present_in_destination
// tags: portable zig needs-libc
// c-note: error sets modelled as i32 codes; @errorCast panic on error.B absent from destination kept as equality check; exit(0) on unexpected error code
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo(set1: i32) -> i32 {
    if (set1 == 1) {
        exit(0);
    }
    return set1;
}

fn main() -> i32 {
    var unused: i32 = foo(1);
    return 1;
}
