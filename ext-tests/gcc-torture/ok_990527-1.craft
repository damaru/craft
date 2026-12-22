// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990527-1.c
// tags: portable c89 needs-libc
// c-note: global sum accesses are in unsafe; parameter j of f is var
// c-note: because f assigns it.
var sum: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn g(i: i32) -> void {
    unsafe {
        sum += i;
    }
}
fn f(var j: i32) -> void {
    var i: i32 = 0;
    for (i = 0; i < 9; i += 1) {
        j += 1;
        g(j);
        j = 9;
    }
}
fn main() -> i32 {
    var sval: i32 = 0;
    f(0);
    unsafe {
        sval = sum;
    }
    if (sval != 81) {
        abort();
    }
    exit(0);
    return 0;
}
