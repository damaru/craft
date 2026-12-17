// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000818-1.c
// tags: portable c89 needs-libc needs-cpp
// c-note: WORK_AROUND is not defined, so the #ifndef branch is kept and the
// c-note: do-while #else branch is dropped. Forward static prototypes are
// c-note: removed by defining helpers before yylex. ISALNUM returns its bool
// c-note: comparison cast to i32; ch != '_' compares to '_' as i32.
// c-note: taking the address of the var global temporary_obstack is unsafe.
var temporary_obstack: ptr void = null;
extern "C" {
    fn exit(code: i32) -> void;
}
fn input() -> i32 {
    return 0;
}
fn ISALNUM(ch: i32) -> i32 {
    return (((ch >= 'A' as i32 && ch <= 'Z' as i32)
        || (ch >= 'a' as i32 && ch <= 'z' as i32)
        || (ch >= '0' as i32 && ch <= '0' as i32))) as i32;
}
fn obstack_1grow(p: ptr ptr void, ch: i32) -> void {
}
fn yylex() -> i32 {
    var ch: i32 = 0;
    while true {
        ch = input();
        if (ISALNUM(ch) != 0) {
            unsafe {
                obstack_1grow((&temporary_obstack) as ptr ptr void, ch);
            }
        } else if (ch != '_' as i32) {
            break;
        }
    }
    return ch;
}
fn main() -> i32 {
    var ch: i32 = yylex();
    var _u: i32 = ch;
    exit(0);
    return 0;
}
