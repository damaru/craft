// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20040805-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the #if __INT_MAX__ < 32768 branch is dropped (int is 32-bit
// c-note: here); noinline attributes are dropped; bar's void * parameter
// c-note: becomes ptr c_char, as only the char buf is passed; accesses to
// c-note: the file-scope array a are inside unsafe; foo's x is a var
// c-note: parameter as foo assigns it.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var a: [2]i32 = [2, 3];
fn bar(x: i32, b: ptr c_char) -> i32 {
    unsafe {
        a[0] += 1;
        return x;
    }
}
fn foo(var x: i32) -> i32 {
    var buf: [65536]c_char = [0 as c_char, ..];
    var y: i32 = 0;
    unsafe {
        y = a[0];
        a[1] = y;
    }
    x = bar(x, (&buf[0]) as ptr c_char);
    y = bar(y, (&buf[0]) as ptr c_char);
    return x + y;
}
fn main() -> i32 {
    if (foo(100) != 102) {
        abort();
    }
    exit(0);
    return 0;
}
