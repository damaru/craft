// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/builtins/strcpy-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: builtins harness test translated standalone (main_test as a plain
// c-note: fn, no main invented). String literals become const c_char
// c-note: arrays (fn test renamed tst: test is reserved); the
// c-note: globals buf/p/i are accessed inside unsafe. The
// c-note: #ifndef __OPTIMIZE_SIZE__ guard resolves to keeping the check.

extern "C" {
    fn abort() -> void;
    fn strcpy(d: ptr c_char, s: ptr const c_char) -> ptr c_char;
}
const sa: [8]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 0];
const sb: [8]c_char = ['b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 0];
const sc: [8]c_char = ['c' as c_char, 'd' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 0];
const sd: [8]c_char = ['d' as c_char, 'e' as c_char, 'f' as c_char, 'g' as c_char, 'h' as c_char, 'i' as c_char, 'j' as c_char, 0];
var buf: [32]c_char = [0, ..];
var p: ptr c_char = null;
var i: i32 = 0;
fn tst() -> ptr c_char {
    var r: ptr c_char = null;
    unsafe {
        var q: ptr const c_char = (&sa[0]) as ptr const c_char;
        var j: i32 = 0;
        while j < 3 {
            if (j == i) {
                q = (&sb[0]) as ptr const c_char;
            } else if (j == i + 1) {
                q = (&sc[0]) as ptr const c_char;
            } else if (j == i + 2) {
                q = (&sd[0]) as ptr const c_char;
            }
            j += 1;
        }
        p = strcpy((&buf[0]) as ptr c_char, q);
        r = strcpy((&buf[0]) as ptr c_char + 16, q);
    }
    return r;
}
fn main_test() -> void {
    var r: ptr c_char = tst();
    unsafe {
        var bp: ptr c_char = (&buf[0]) as ptr c_char;
        if (r != bp + 16 || p != bp) {
            abort();
        }
    }
}
