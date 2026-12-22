// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20021011-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: __builtin_strcpy/__builtin_strcmp map to strcpy/strcmp from
// c-note: string.h; the literal mystring is a NUL-terminated c_char const
// c-note: array so no raw_ptr is needed; global buf accesses and pointer
// c-note: arithmetic are inside unsafe.
use libc = cinclude("stdlib.h");
use strlib = cinclude("string.h");
var buf: [64]c_char = [0, ..];
const mystr: [9]c_char = [109, 121, 115, 116, 114, 105, 110, 103, 0];
fn main() -> i32 {
    var i: i32 = 0;
    var r: ptr c_char = null;
    unsafe {
        r = strlib.strcpy((&buf[0]) as ptr c_char, (&mystr[0]) as ptr const c_char);
        if (strlib.strcmp((&buf[0]) as ptr const c_char, (&mystr[0]) as ptr const c_char) != 0) {
            libc.abort();
        }
        for (i = 0; i < 16; i += 1) {
            r = strlib.strcpy((((&buf[0]) as ptr c_char) + i), (&mystr[0]) as ptr const c_char);
            if (strlib.strcmp((((&buf[0]) as ptr c_char) + i) as ptr const c_char, (&mystr[0]) as ptr const c_char) != 0) {
                libc.abort();
            }
        }
    }
    return 0;
}
