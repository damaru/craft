// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr37976.c
// tags: portable c89 gcc-ext
// c-note: __builtin_strspn is rewritten as a plain strspn extern
// c-note: declaration. 'a' is 97. The "" literal becomes a
// c-note: file-scope zero array (static lifetime); the pointer
// c-note: casts and stepping are inside unsafe. The loop condition
// c-note: *(cp += n) is sequenced as step, then test *cp.
var empty_arr: [1]c_char = [0, ..];
extern "C" {
    fn strspn(s: ptr const c_char, accept: ptr const c_char) -> usize;
}
fn percent_x(ch: i32, p: ptr c_char, ok_chars: ptr c_char) -> void {
    var cp: ptr c_char = null;
    if (ch == 97) {
        cp = p;
    } else {
        unsafe { cp = (&empty_arr[0]) as ptr c_char; }
    }
    while (true) {
        var adv: usize = 0;
        unsafe {
            adv = strspn(cp as ptr const c_char, ok_chars as ptr const c_char);
            cp = cp + adv;
        }
        var cv: c_char = 0;
        unsafe { cv = *cp; }
        if (cv == (0 as c_char)) {
            break;
        }
    }
}
