// q: Q70 Q148
// Q70: C-keyword, reserved and `sc_`-prefixed names are escaped in the emitted
// C, and a `pub extern "C" fn` keeps its exact C name.  `std/error`'s
// `errno`/`set_errno` wrappers are safe calls.  This fixture's `main` is the
// `fn main() -> void` form (Q148's second form is ok_main_forms.sc).
// run: 114 22
use io = cinclude("stdio.h");
use e = include("std/error.sc");

pub extern "C" fn c57_export_add(a: i32, b: i32) -> i32 {
    return a + b;
}

fn main() -> void {
    var int: i32 = 4;
    var long: i32 = 6;
    var short: i32 = 7;
    var double: i32 = 8;
    var unsigned: i32 = 9;
    var float: i32 = 10;
    var sc_alpha: i32 = 12;
    var sc_beta: i32 = 13;
    var size_t: i32 = 14;
    var NULL: i32 = 15;
    var errno: i32 = 16;
    const total: i32 = c57_export_add(int, long) + short + double + unsigned
                       + float + sc_alpha + sc_beta + size_t + NULL + errno;
    e.set_errno(22);
    const ev: c_int = e.errno();
    unsafe {
        io.printf("%d %d\n", total, ev as i32);
    }
}
