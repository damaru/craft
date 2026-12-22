// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000910-2.c
// tags: portable c89 needs-libc needs-cpp
// c-note: strchr is not in the c99 prelude so it is a hand extern. list is a
// c-note: var global array of str; reading list[i] and casting raw_ptr(fmt) to
// c-note: ptr const c_char are inside unsafe. sizeof(list)/sizeof(*list) is the
// c-note: type form sizeof([2]str)/sizeof(str). bar returns the bool comparison
// c-note: cast to i32.
var list: [2]str = ["*", "e"];
extern "C" {
    fn strchr(s: ptr const c_char, c: c_int) -> ptr c_char;
    fn abort() -> void;
    fn exit(code: i32) -> void;
}
fn bar(fmt: ptr const c_char) -> i32 {
    return (strchr(fmt, '*' as c_int) != null) as i32;
}
fn foo() -> void {
    var i: i32 = 0;
    for (i = 0; i < (sizeof([2]str) / sizeof(str)) as i32; i += 1) {
        var fmt: str = "";
        var has_star: bool = false;
        unsafe {
            fmt = list[i];
            has_star = bar(raw_ptr(fmt) as ptr const c_char) != 0;
        }
        if (has_star) {
            continue;
        }
        if (i == 0) {
            abort();
        } else {
            exit(0);
        }
    }
}
fn main() -> i32 {
    foo();
    return 0;
}
