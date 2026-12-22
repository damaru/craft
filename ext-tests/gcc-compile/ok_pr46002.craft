// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr46002.c
// tags: portable c89 needs-libc gcc-ext
// c-note: dg option -fira-algorithm=priority dropped (no code effect).
// c-note: __builtin_strncmp/__builtin_strlen are rewritten as plain
// c-note: strncmp/strlen from cinclude string.h (incidental builtins).
// c-note: *p reads and p++ are sequenced inside unsafe per iteration.
use sl = cinclude("string.h");
fn foo(var p: ptr ptr c_char, cmp: ptr c_char, i: c_uint) -> ptr ptr c_char {
    while (true) {
        var cur: ptr c_char = null;
        unsafe {
            cur = *p;
        }
        if (cur == null) {
            break;
        }
        var cur_const: ptr const c_char = null;
        var cmp_const: ptr const c_char = null;
        unsafe {
            cur_const = cur as ptr const c_char;
            cmp_const = cmp as ptr const c_char;
        }
        var r: c_int = sl.strncmp(cur_const, cmp_const, i as usize);
        if (r != 0) {
            var len: usize = sl.strlen(cur_const);
            if ((i as usize) == len) {
                break;
            }
        }
        unsafe {
            p = p + 1;
        }
    }
    return p;
}
