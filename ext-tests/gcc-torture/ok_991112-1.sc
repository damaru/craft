// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/991112-1.c
// tags: portable c89 needs-libc
// c-note: isprint is declared in an extern "C" block with c99.sc
// c-note: spellings; the octal escape '\002' is spelled '\x02'.
extern "C" {
    fn abort() diverges;
    fn isprint(c: c_int) -> c_int;
}
fn rl_show_char(c: i32) -> i32 {
    return 0;
}
fn rl_character_len(c: i32, pos: i32) -> i32 {
    if (isprint(c as c_int) != 0) {
        return 1;
    }
    return 2;
}
fn main() -> i32 {
    var x: (i32, i32) -> i32 = rl_character_len;
    if (x('a' as i32, 1) != 1) {
        abort();
    }
    if (x('\x02' as i32, 1) != 2) {
        abort();
    }
    return 0;
}
