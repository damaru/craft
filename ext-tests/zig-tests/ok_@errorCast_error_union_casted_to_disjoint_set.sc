// source: refs/zig/test/safety/@errorCast_error_union_casted_to_disjoint_set
// tags: portable zig needs-libc
// c-note: error unions modelled as i32 codes; @errorCast panic on error.Bar absent from destination kept as equality check; exit(0) on unexpected error code
extern "C" {
    fn exit(status: c_int) -> void;
}

fn foo() -> i32 {
    return 1;
}

fn main() -> i32 {
    var bar: i32 = foo();
    if (bar == 1) {
        exit(0);
    }
    return 1;
}
