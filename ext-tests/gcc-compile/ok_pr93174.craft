// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr93174.c
// tags: portable c89
// c-note: the bool comparison stored into the unsigned long
// c-note: long array element converts with as c_ulonglong;
// c-note: the post-decrement in while (e--) is sequenced;
// c-note: global array accesses are inside unsafe.
extern "C" {
    fn bar() -> void;
}
var a: [2]c_ulonglong = [0 as c_ulonglong, 0 as c_ulonglong];
fn foo(c: i32) -> void {
    var e: i32 = c >> 2;
    unsafe {
        a[0] = a[0] + (c as c_ulonglong);
        a[1] = (a[0] < (c as c_ulonglong)) as c_ulonglong;
    }
    while (e != 0) {
        e -= 1;
        bar();
    }
}
