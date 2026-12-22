// source: refs/zig/test/errors/dereferencing_invalid_payload_ptr_at_comptime
// tags: portable zig needs-libc
// c-note: dereferencing payload pointer after optional/error unset kept as null/error checks: on invalid exit(0) mirroring Zig comptime error, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var val: c_uchar = 15;
    var opt_ptr: ptr c_uchar = (&val) as ptr c_uchar;
    opt_ptr = null;
    if (opt_ptr == null) {
        exit(0);
    }
    return 1;
}
