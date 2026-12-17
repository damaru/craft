// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/990324-1.c
// tags: portable c89 needs-libc
// c-note: long is c_long and (signed char) is c_schar; the argument
// c-note: 0xffffff01 exceeds i32 max as a literal, so it is composed
// c-note: as (-255) as c_long, which has the same low byte 0x01 that
// c-note: the (signed char) conversion under test observes.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn f(i: c_long) -> void {
    var sc: c_schar = i as c_schar;
    if (sc < (0 as c_schar) || sc == (0 as c_schar)) {
        abort();
    } else {
        exit(0);
    }
}
fn main() -> i32 {
    var lv: c_long = (-255) as c_long;
    f(lv);
    return 0;
}
