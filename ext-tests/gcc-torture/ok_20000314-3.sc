// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000314-3.c
// tags: portable c89 needs-libc
// c-note: K&R attr_eq and attr_string parameters become ptr c_char;
// c-note: attr_string is defined before attr_eq to satisfy SafeC ordering
// c-note: (C had a forward prototype). arg0/arg1 become const [5]c_char
// c-note: arrays initialized from the C string literals; their element
// c-note: addresses are the pointers compared in attr_rtx.
const arg0: [5]c_char = ['a' as c_char, 'r' as c_char, 'g' as c_char, '0' as c_char, 0];
const arg1: [5]c_char = ['a' as c_char, 'r' as c_char, 'g' as c_char, '1' as c_char, 0];
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn attr_string(s: ptr c_char) -> ptr c_char {
    return s;
}
fn attr_rtx(varg0: ptr c_char, varg1: ptr c_char) -> void {
    if (varg0 != ((&arg0[0]) as ptr c_char)) {
        abort();
    }
    if (varg1 != ((&arg1[0]) as ptr c_char)) {
        abort();
    }
    return;
}
fn attr_eq(name: ptr c_char, value: ptr c_char) -> void {
    attr_rtx(attr_string(name), attr_string(value));
}
fn main() -> i32 {
    attr_eq((&arg0[0]) as ptr c_char, (&arg1[0]) as ptr c_char);
    exit(0);
    return 0;
}
