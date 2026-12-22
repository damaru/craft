// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/960209-1.c
// tags: portable c89 needs-libc
// c-note: K&R parameters normalized to typed params. Locals p/q/r/s
// c-note: are uninitialised in C and become 0. Reading the yabba
// c-note: global and the a_ptr store are inside unsafe; the two
// c-note: ternaries are sequenced if/else statements.
struct a_struct { a_character: c_uchar }
var an_array: [5]a_struct = [a_struct { a_character: 0 }, ..];
var a_ptr: ptr a_struct = null;
var yabba: i32 = 1;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(a: c_uchar, b: c_ulong) -> i32 {
    var i: c_long = 0;
    var j: c_long = 0;
    var p: c_long = 0;
    var q: c_long = 0;
    var r: c_long = 0;
    var s: c_long = 0;
    var flag: i32 = 0;
    unsafe {
        flag = yabba;
    }
    if (b != (0 as c_ulong)) {
        if (flag != 0) {
            return -1;
        }
        s = ((4000000 as c_ulong) / b) as c_long;
        for (var ii: c_long = 0; ii < 11; ii += 1) {
            for (var jj: c_long = 0; jj < 256; jj += 1) {
                var lhs: c_long = 0;
                var rhs: c_long = 0;
                if ((p - s) < (0 as c_long)) {
                    lhs = -s;
                } else {
                    lhs = 0;
                }
                if ((q - s) < (0 as c_long)) {
                    rhs = -s;
                } else {
                    rhs = q;
                }
                if (lhs < rhs) {
                    r = ii;
                }
            }
        }
    }
    if (flag != 0) {
        return 0;
    }
    unsafe {
        a_ptr = (&an_array[a as usize]) as ptr a_struct;
        (*a_ptr).a_character = r as c_uchar;
    }
    return 0;
}
fn main() -> i32 {
    if (f((1 as c_uchar), (0 as c_ulong)) != 0) {
        abort();
    }
    exit(0);
    return 0;
}
