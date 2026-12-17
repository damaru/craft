// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20050218-1.c
// tags: portable c89 needs-libc
// c-note: the const char *a[16] string table becomes const c_char rows
// c-note: (zero-padded, as the literals are NUL-terminated); pointers
// c-note: to row starts feed strlen/strncmp. foo's x parameter is
// c-note: ptr const c_char as it is only read. Row address and pointer
// c-note: arithmetic are inside unsafe.
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
    fn strncmp(a: ptr const c_char, b: ptr const c_char, n: usize) -> c_int;
}
const a_rows: [16][4]c_char = [['a' as c_char, 0 as c_char, 0 as c_char, 0 as c_char], ['b' as c_char, 'c' as c_char, 0 as c_char, 0 as c_char], ['d' as c_char, 'e' as c_char, 0 as c_char, 0 as c_char], ['f' as c_char, 'g' as c_char, 'h' as c_char, 0 as c_char], ..];
fn foo(x: ptr const c_char, y: ptr const c_char, n: usize) -> i32 {
    var i: usize = 0;
    var j: usize = 0;
    while (i < n) {
        var ap: ptr const c_char = null;
        var sp: ptr const c_char = null;
        unsafe {
            ap = (&a_rows[i][0]) as ptr const c_char;
            sp = x + j;
        }
        var slen: usize = strlen(ap);
        if (strncmp(sp, ap, slen) != 0) {
            return 2;
        }
        j += slen;
        if (y != null) {
            j += strlen(y);
        }
        i += 1;
    }
    return 0;
}
fn main() -> i32 {
    var arr: [6]c_char = ['a' as c_char, 'b' as c_char, 'c' as c_char, 'd' as c_char, 'e' as c_char, 0 as c_char];
    if (foo((&arr[0]) as ptr const c_char, null, 3) != 0) {
        abort();
    }
    return 0;
}
