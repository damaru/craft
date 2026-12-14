// source: refs/zig/test/errors/invalid_if_expr_result_location_coercion
// tags: portable zig needs-libc
// exit: 0
// c-note: if-expr coerces u16 256 to u8 in then/else cannot represent kept as v>255 check; exit(0) on overflow
extern "C" { fn exit(status: c_int) -> void; }
fn main() -> i32 {
    var invalid: i32 = 256;
    if (invalid > 255) { exit(0); }
    return 1;
}
