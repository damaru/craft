// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921019-1.c
// tags: portable c89 needs-libc
// c-note: The file-scope foo table is only used in main, so it becomes
// c-note: a local; &("X"[0]) goes through a named str var (raw_ptr
// c-note: of a literal is E306) and the cast/store are in unsafe.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}

fn main() -> i32 {
    var s: str = "X";
    var foo: [1]ptr void = [null];
    unsafe { foo[0] = (&s[0]) as ptr void; }
    var ch: c_char = 0;
    unsafe {
        var cp: ptr c_char = foo[0] as ptr c_char;
        ch = *cp;
    }
    if (ch != 'X' as c_char) { abort(); }
    exit(0);
    return 0;
}
