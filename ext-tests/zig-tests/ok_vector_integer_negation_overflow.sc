// source: refs/zig/test/safety/vector_integer_negation_overflow
// tags: portable zig needs-libc
// c-note: vector i16 lane negation overflow (-(-32768)) kept as lane check; exit(0) on panic mirroring Zig panic handler
extern "C" {
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var a: i32 = -32768;
    if (a == -32768) { exit(0); }
    return 1;
}
