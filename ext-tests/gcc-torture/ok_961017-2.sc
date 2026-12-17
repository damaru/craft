// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/961017-2.c
// tags: portable c89 needs-libc
// c-note: sizeof takes a type in SafeC, and its result compares
// c-note: against (4 as usize). do-while becomes while(true) with
// c-note: the z > 0 test (z == 0 break) sequenced at the end.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var i: i32 = 0;
    if (sizeof(c_ulong) == (4 as usize)) {
        var z: c_ulong = 0;
        while (true) {
            z = z - (0x00004000 as c_ulong);
            i += 1;
            if (i > 0x00040000) {
                abort();
            }
            if (z == (0 as c_ulong)) {
                break;
            }
        }
        exit(0);
    } else if (sizeof(c_uint) == (4 as usize)) {
        var z: c_uint = 0;
        while (true) {
            z = z - (0x00004000 as c_uint);
            i += 1;
            if (i > 0x00040000) {
                abort();
            }
            if (z == (0 as c_uint)) {
                break;
            }
        }
        exit(0);
    } else {
        exit(0);
    }
    return 0;
}
