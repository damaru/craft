// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20080813-1.c
// tags: portable c89 needs-libc
// c-note: sizeof conditions resolved by hand: sizeof(int)=4 != sizeof(short)=2
// c-note: so main does not return early; sizeof(short)=2 > 1 so bar runs.
// c-note: Negative arguments to c_ushort parameters written as 65535.
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_ushort) -> void {
    var y: c_schar = 0 as c_schar - 1 as c_schar;
    if ((x as i32) == (y as i32)) {
        abort();
    }
    return;
}
fn bar(x: c_ushort) -> void {
    var y: c_uchar = 0 as c_uchar - 1 as c_uchar;
    if ((x as i32) == (y as i32)) {
        abort();
    }
    return;
}
fn main() -> i32 {
    foo(65535 as c_ushort);
    bar(65535 as c_ushort);
    return 0;
}
