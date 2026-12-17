// source: refs/tinycc/tests/tests2/80_flexarray.c
// tags: portable c99 needs-libc gcc-ext
// c-note: flexible array members [] widened to [1] (indexing/reads
// c-note: of a [0] member are E300, TI-14); static q in main becomes
// c-note: a plain local (its persistence is unobserved). The GNU
// c-note: empty[] global widens to empty_g [1]i32.
use io = cinclude("stdio.h");

struct wchar { data: ptr c_char, mem: [1]c_char }
struct wint { data: ptr c_char, mem: [1]i32 }
const bugs_arr: [5]c_char = [98, 117, 103, 115, 0];
var empty_g: [1]i32 = [0];
fn f1char() -> i32 {
    var s: [9]c_char = ['n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 0 as c_char, 0 as c_char, 0 as c_char];
    var q: wchar = wchar { data: (&bugs_arr[0]) as ptr c_char, mem: [0 as c_char] };
    if (q.data == null) {
        return 1;
    }
    return (s[0] == (0 as c_char)) as i32;
}
fn f1int() -> i32 {
    var s: [9]c_char = ['n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 0 as c_char, 0 as c_char, 0 as c_char];
    var q: wint = wint { data: (&bugs_arr[0]) as ptr c_char, mem: [0] };
    if (q.data == null) {
        return 1;
    }
    return (s[0] == (0 as c_char)) as i32;
}
fn main() -> i32 {
    var s: [9]c_char = ['n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 'n' as c_char, 'o' as c_char, 0 as c_char, 0 as c_char, 0 as c_char];
    var q: wchar = wchar { data: (&bugs_arr[0]) as ptr c_char, mem: ['c' as c_char] };
    if (q.data == null) {
        io.printf("bla\n");
    }
    if (f1char() != 0 || f1int() != 0) {
        io.printf("bla\n");
    }
    return (s[0] == (0 as c_char)) as i32;
}
