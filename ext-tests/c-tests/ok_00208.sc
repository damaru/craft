// source: refs/c-testsuite/tests/single-exec/00208.c
// tags: portable c99 needs-libc needs-cpp
// review: ok
// c-note: char s[9]="nonono" becomes the byte array [110,111,...] with
// zero fill; the {"bugs"} struct initialisers set data through raw_ptr of
// a str var because a literal does not cast to ptr c_char; !s[0] is
// s[0] == 0 because ! needs a bool; the function-static q in main becomes
// a local var, it is never read
extern "C" {
    fn printf(fmt: ptr const c_char, ...) -> c_int;
}
struct wchar { data: ptr c_char, mem: [1]c_char }
struct wint { data: ptr c_char, mem: [1]i32 }
fn f1char() -> i32 { unsafe {
    var s: [9]c_char = [110, 111, 110, 111, 110, 111, ..];
    var data: str = "bugs";
    var q: wchar = wchar { data: raw_ptr(data) as ptr c_char };
    return (s[0] == 0) as i32;
} }
fn f1int() -> i32 { unsafe {
    var s: [9]c_char = [110, 111, 110, 111, 110, 111, ..];
    var data: str = "bugs";
    var q: wint = wint { data: raw_ptr(data) as ptr c_char };
    return (s[0] == 0) as i32;
} }
fn main() -> i32 { unsafe {
    var s: [9]c_char = [110, 111, 110, 111, 110, 111, ..];
    var data: str = "bugs";
    var q: wchar = wchar { data: raw_ptr(data) as ptr c_char, mem: [99, ..] };
    if ((f1char() != 0) || (f1int() != 0)) {
        var r: c_int = printf("bla\n");
    }
    return (s[0] == 0) as i32;
} }