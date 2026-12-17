// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr91632.c
// tags: portable c89 needs-libc
// c-note: noipa dropped and the -fwrapv harness flag is dropped;
// c-note: switch on char becomes match on (x as i32) with the
// c-note: case characters spelled as their codes 34 60 62 92 94
// c-note: 96 123 124 125 (double-quote, angle brackets, backslash,
// c-note: caret, backquote, braces and pipe).
extern "C" {
    fn abort() -> void;
}
fn foo(x: c_char) -> i32 {
    match (x as i32) {
        34 => { return 0; }
        60 => { return 0; }
        62 => { return 0; }
        92 => { return 0; }
        94 => { return 0; }
        96 => { return 0; }
        123 => { return 0; }
        124 => { return 0; }
        125 => { return 0; }
        default => { return 1; }
    }
}
fn main() -> i32 {
    if (foo('h' as c_char) == 0) {
        abort();
    }
    return 0;
}
