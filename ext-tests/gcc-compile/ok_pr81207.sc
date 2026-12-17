// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr81207.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strstr is incidental and becomes plain strstr,
// c-note: declared extern C. A file-scope const ptr array cannot be
// c-note: initialised with string literals (E300 str vs ptr const),
// c-note: so the table is built locally inside unsafe from named str
// c-note: consts via (&sq[0]) as ptr const c_char.
extern "C" {
    fn strstr(haystack: ptr const c_char, needle: ptr const c_char) -> ptr const c_char;
}
const sq: str = "'";
const se: str = "";
fn foo(d: ptr const c_char) -> i32 {
    var btab: [2]ptr const c_char = [null, null];
    unsafe {
        btab[0] = ((&sq[0]) as ptr const c_char);
        btab[1] = ((&se[0]) as ptr const c_char);
    }
    var e: i32 = 0;
    while (true) {
        var needle: ptr const c_char = null;
        unsafe {
            needle = btab[e as usize];
        }
        if (needle == null) {
            break;
        }
        if (strstr(d, needle) != null) {
            return 1;
        }
        e = (e + 1);
    }
    return 0;
}
