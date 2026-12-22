// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/950915-1.c
// tags: portable c89 needs-libc
// c-note: Reading the var globals a and b is inside unsafe; the
// c-note: (long long) casts become as c_longlong, and the result
// c-note: is cast back to c_long (the C return-type conversion).
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: c_long = 100000;
var b: c_long = 21475;
fn f() -> c_long {
    unsafe {
        var av: c_longlong = a as c_longlong;
        var bv: c_longlong = b as c_longlong;
        return ((av * bv) >> (16 as c_longlong)) as c_long;
    }
}
fn main() -> i32 {
    var r: c_long = f();
    if (r < (0 as c_long)) {
        abort();
    }
    exit(0);
    return 0;
}
