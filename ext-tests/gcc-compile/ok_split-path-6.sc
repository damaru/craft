// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/split-path-6.c
// tags: portable c89 needs-cpp
// c-note: extern globals (_impure_ptr, contextbufs,
// c-note: contextoffset, sflag) are defined var globals read
// c-note: in unsafe (extern data has no SafeC form); the
// c-note: five prototypes are one extern "C" block. bufsize
// c-note: and hadnl are read uninitialised in C; they are
// c-note: zero-initialised here, as is register char *g
// c-note: (null). The pre-dec/post-inc pointer field steps
// c-note: in givehelp and the lookharder deref loop are
// c-note: sequenced explicitly; register is dropped.
struct __sFILE {
    _p: ptr c_uchar,
    _r: i32
}
type __FILE = __sFILE;
struct _reent {
    _stdin: ptr __FILE,
    _stdout: ptr __FILE,
    _stderr: ptr __FILE
}
var impure_ptr_g: ptr _reent = null;
var contextbufs_g: [10][1024]c_char = [[0, ..], ..];
var contextoffset_g: i32 = 0;
var sflag_g: i32 = 0;
extern "C" {
    fn strtosichar(s: ptr c_char, v: i32) -> i32;
    fn ichartosstr(v: i32, v2: i32) -> i32;
    fn treeinsert(a: i32, b: i32, c: i32) -> void;
    fn stop() -> void;
    fn __srget_r(r: ptr _reent, f: ptr __FILE) -> i32;
}
fn givehelp(interactive: i32) -> void {
    if (interactive != 0) {
        var done: bool = false;
        while (!done) {
            var cval: i32 = 0;
            unsafe {
                var re: ptr _reent = impure_ptr_g;
                var fp: ptr __FILE = (*re)._stdin;
                (*fp)._r = ((*fp)._r - 1);
                if ((*fp)._r < 0) {
                    cval = __srget_r(re, (*re)._stdin);
                } else {
                    var pp: ptr c_uchar = (*fp)._p;
                    cval = (*pp) as i32;
                    (*fp)._p = pp + (1 as usize);
                }
            }
            if (cval == (' ' as i32)) {
                done = true;
            }
        }
    }
}
fn oof() -> void {
    var bufsize: i32 = 0;
    var hadnl: i32 = 0;
    while (true) {
        var is_half: bool = (bufsize == (((sizeof(typeof(contextbufs_g[0])) as i32) / 2) - 1));
        if (is_half) {
            var c0: c_char = 0;
            var p1: ptr c_char = null;
            unsafe {
                c0 = contextbufs_g[0][0];
                p1 = (&contextbufs_g[0][1]) as ptr c_char;
            }
            var isstar: i32 = 0;
            if (c0 == ('*' as c_char)) {
                isstar = 1;
            }
            var is_at: bool = (c0 == ('*' as c_char) || c0 == ('@' as c_char));
            if (is_at) {
                treeinsert(ichartosstr(strtosichar(p1, 0), 1), (100 + (4 * 20) + 4), isstar);
            }
        }
        if (hadnl != 0) {
            unsafe {
                contextoffset_g = 0;
            }
        } else {
            unsafe {
                contextoffset_g = (contextoffset_g + bufsize);
            }
        }
        var sf: i32 = 0;
        unsafe {
            sf = sflag_g;
        }
        if (sf != 0) {
            stop();
        }
    }
}
fn lookharder(string: ptr c_char) -> void {
    var g: ptr c_char = null;
    var s: ptr c_char = string;
    while (true) {
        var ch: c_char = 0;
        unsafe {
            ch = *s;
        }
        if (ch == (0 as c_char)) {
            break;
        }
        if (ch == ('*' as c_char)) {
            unsafe {
                *g = ('.' as c_char);
                g = g + (1 as usize);
            }
        } else {
            unsafe {
                *g = ch;
                g = g + (1 as usize);
            }
        }
        unsafe {
            s = s + (1 as usize);
        }
    }
}