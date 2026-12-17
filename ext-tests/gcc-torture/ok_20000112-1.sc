// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000112-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: K&R fmt parameter normalized to ptr const c_char; strchr is
// c-note: declared in an extern "C" block because it is not in c99.sc.
// c-note: string literal args to special_format become [3]c_char arrays so
// c-note: they can be passed as ptr const c_char.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
}
fn special_format(fmt: ptr const c_char) -> i32 {
    if (strchr(fmt, '*' as c_int) != null || strchr(fmt, 'V' as c_int) != null || strchr(fmt, 'S' as c_int) != null || strchr(fmt, 'n' as c_int) != null) {
        return 1;
    }
    return 0;
}
fn main() -> i32 {
    var ee: [3]c_char = ['e' as c_char, 'e' as c_char, 0];
    var se: [3]c_char = ['*' as c_char, 'e' as c_char, 0];
    if (special_format((&ee[0]) as ptr const c_char) != 0) {
        abort();
    }
    if (special_format((&se[0]) as ptr const c_char) == 0) {
        abort();
    }
    exit(0);
    return 0;
}
