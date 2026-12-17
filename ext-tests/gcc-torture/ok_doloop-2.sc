// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/doloop-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: volatile is dropped (no SafeC volatile) and the global i is
// c-note: named gi, accessed inside unsafe. The do-while becomes a
// c-note: while (true) loop with the --z test at the end; USHRT_MAX + 1U
// c-note: folds to 65535 + 1 as c_uint.
var gi: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var z: c_ushort = 0 as c_ushort;
    while (true) {
        unsafe {
            gi += 1 as c_uint;
        }
        z -= 1 as c_ushort;
        if (!(z > (0 as c_ushort))) {
            break;
        }
    }
    unsafe {
        var expected: c_uint = (65535 as c_uint) + (1 as c_uint);
        if (gi != expected) {
            abort();
        }
    }
    exit(0);
    return 0;
}
