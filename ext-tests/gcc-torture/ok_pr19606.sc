// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr19606.c
// tags: portable c89 needs-libc
// c-note: the (unsigned int)(signed int) conversion is spelled with
// c-note: explicit as casts through i32, and the long long division and
// c-note: remainder are computed in c_longlong then narrowed to i32.
// c-note: The file-scope signed char a is read inside unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: c_schar = (-4 as c_schar);
fn foo() -> i32 {
    var av: i32 = 0;
    unsafe { av = a as i32; }
    var u: c_uint = av as c_uint;
    var q: c_longlong = (u as c_longlong) / 2;
    return q as i32;
}
fn bar() -> i32 {
    var av: i32 = 0;
    unsafe { av = a as i32; }
    var u: c_uint = av as c_uint;
    var q: c_longlong = (u as c_longlong) % 5;
    return q as i32;
}
fn main() -> i32 {
    var u: c_uint = ((-4 as c_schar) as i32) as c_uint;
    var r: i32 = foo();
    if (r != (((u as c_longlong) / 2) as i32)) { abort(); }
    r = bar();
    if (r != (((u as c_longlong) % 5) as i32)) { abort(); }
    exit(0);
    return 0;
}
