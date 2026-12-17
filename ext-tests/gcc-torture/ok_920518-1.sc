// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/ieee/920518-1.c
// tags: portable c89 needs-libc
// c-note: The unsigned value goes through a u32 item (a c_uint literal
// c-note: that large is E313). The float globals become locals (item
// c-note: float consts are E603); f1 is only referenced to keep it.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

const usrc: u32 = 2147483839;
var u: c_uint = usrc as c_uint;
fn main() -> i32 {
    var f0: f32 = 2147483648.0;
    var f1: f32 = 2147483904.0;
    var f: f32 = 0.0;
    unsafe { f = u as f32; }
    if (f == f0) { abort(); }
    var cmp: i32 = (f == f1) as i32;
    exit(0);
    return 0;
}
