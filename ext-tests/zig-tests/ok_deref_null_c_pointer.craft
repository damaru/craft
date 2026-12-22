// source: refs/zig/test/safety/deref_null_c_pointer
// tags: portable zig needs-libc
// c-note: dereference of null C pointer kept as null check in custom panic style: on null exit(0) as Zig panic handler does for this message, otherwise return 1
extern "C" {
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var p: ptr c_uchar = null;
    if (p == null) {
        exit(0);
    }
    var v: c_uchar = *p;
    if (v == 0) {
        return 1;
    }
    return 1;
}
