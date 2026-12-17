// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/921117-1.c
// tags: portable c89 needs-libc gcc-ext
// c-note: struct s is renamed s_s (tag/value namespace). The global
// c-note: cell is written and copied inside unsafe. __builtin_strcpy/
// c-note: strcmp are incidental and become the library functions.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
struct s_s { text: [11]c_char, flag: i32 }
var cell: s_s = s_s { text: [0, ..], flag: 0 };
fn check(p: s_s) -> i32 {
    if (p.flag != 99) { return 1; }
    var r: c_int = strcmp((&p.text[0]) as ptr const c_char, "0123456789");
    return r as i32;
}
fn main() -> i32 {
    var cp: s_s = s_s { text: [0, ..], flag: 0 };
    unsafe {
        cell.flag = 99;
        var r: ptr c_char = strcpy((&cell.text[0]) as ptr c_char, "0123456789");
        cp = cell;
    }
    if (check(cp) != 0) { abort(); }
    exit(0);
    return 0;
}
