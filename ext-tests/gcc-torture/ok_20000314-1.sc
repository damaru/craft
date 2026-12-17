// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000314-1.c
// tags: portable c89 needs-libc
// c-note: the integer-to-pointer casts and char dereferences are inside
// c-note: unsafe; the dereferenced char is compared as c_char.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    unsafe {
        var winds: c_long = 0;
        while (winds != 0) {
            if (*(winds as ptr c_char) != (0 as c_char)) {
                break;
            }
        }
        if (winds == 0 || winds != 0 || *(winds as ptr c_char) != (0 as c_char)) {
            exit(0);
        }
        abort();
    }
    return 0;
}
