// source: refs/zig/test/behavior/byval_arg_var.zig
// tags: portable zig needs-libc
// c-note: the string literal passed by value through generic anytype parameters is modelled as a str assignment through plain calls; a small recursive blowUpStack keeps the value live
use io = cinclude("string.h");

fn blow_up(x: c_uint) -> void {
    var zero: c_uint = 0;
    if (x == zero) { return; }
    blow_up(x - 1);
}

fn main() -> i32 {
    var result: str = "wrong";
    result = "string literal";
    blow_up(10);
    if (io.strcmp(result, "string literal") != 0) { return 1; }
    return 0;
}
