// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/doloop-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: volatile is dropped (no SafeC volatile) and the global i is
// c-note: named gi, accessed inside unsafe. The do-while becomes a
// c-note: while (true) loop with the --z test at the end; UCHAR_MAX + 1U
// c-note: folds to 256 as c_uint.
var gi: c_uint = 0 as c_uint;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn main() -> i32 {
    var z: c_uchar = 0 as c_uchar;
    while (true) {
        unsafe {
            gi += 1 as c_uint;
        }
        z -= 1 as c_uchar;
        if (!(z > (0 as c_uchar))) {
            break;
        }
    }
    unsafe {
        if (gi != (256 as c_uint)) {
            abort();
        }
    }
    exit(0);
    return 0;
}
