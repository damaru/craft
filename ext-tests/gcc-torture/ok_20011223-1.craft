// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011223-1.c
// tags: portable c89 needs-libc
// c-note: case labels are converted to the promoted int type of the
// c-note: controlling signed char expression, so the match is on the promoted
// c-note: i32 value v (which is -1, not 255).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var i: i32 = 0;

fn main() -> i32 {
    var sc: c_schar = 0 as c_schar;
    unsafe {
        i = -1;
        sc = i as c_schar;
    }
    var v: i32 = sc as i32;
    match v {
        255 => { abort(); }
        default => { exit(0); }
    }
    return 0;
}
