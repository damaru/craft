// source: refs/tinycc/tests/tests2/91_ptr_longlong_arith32.c
// tags: portable c89 needs-libc
// run: data = "0123-5678"
// c-note: data+r steps a byte pointer by the ull offset inside
// c-note: unsafe; the uint store adds (a-b) truncated to c_uint
// c-note: ((5-12) in ull, low 32 bits), matching the C conversion.
use io = cinclude("stdio.h");

var t_g: [10]c_char = [48, 49, 50, 51, 52, 53, 54, 55, 56, 0];
fn main() -> i32 {
    var data: ptr c_char = null;
    var r: c_ulonglong = 4 as c_ulonglong;
    var a: c_uint = 5 as c_uint;
    var b: c_ulonglong = 12 as c_ulonglong;
    var diff: c_uint = ((a as c_ulonglong) - b) as c_uint;
    unsafe {
        data = (&t_g[0]) as ptr c_char;
        var pb: ptr c_char = data + (r as usize);
        var pu: ptr c_uint = pb as ptr c_uint;
        *pu = *pu + diff;
    }
    io.printf("data = \"%s\"\n", data);
    return 0;
}
