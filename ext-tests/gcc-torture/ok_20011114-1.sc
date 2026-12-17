// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20011114-1.c
// tags: portable c89 needs-libc
// c-note: the array parameter decays to ptr c_char; the string literal "xy"
// c-note: becomes a local char array passed by address; the redundant extern
// c-note: redeclaration is dropped.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn foo(bar: ptr c_char) -> c_char {
    unsafe {
        return bar[1];
    }
}

fn main() -> i32 {
    var s: [3]c_char = ['x' as c_char, 'y' as c_char, 0 as c_char];
    if foo((&s[0]) as ptr c_char) != ('y' as c_char) {
        abort();
    }
    exit(0);
    return 0;
}
