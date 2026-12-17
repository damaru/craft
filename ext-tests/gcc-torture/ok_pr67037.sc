// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr67037.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the K&R empty-parameter function pointer extfunc is
// c-note: concretised as (ptr c_char) -> c_long and the global is
// c-note: initialised to f_fn, which ignores its argument (the C
// c-note: main assignment extfunc = f); the (void*)extfunc()
// c-note: null test becomes a zero test on the long result; goto
// c-note: done becomes the structured if; *d++/*s++ pointer bumps
// c-note: are sequenced in unsafe; noinline/noclone dropped.
extern "C" {
    fn abort() -> void;
}
fn f_fn(p: ptr c_char) -> c_long {
    return 0 as c_long;
}
var gextfunc: (ptr c_char) -> c_long = f_fn;
fn lstrcpynW(var d: ptr c_short, var s: ptr const c_short, n: i32) -> void {
    var count: c_uint = n as c_uint;
    unsafe {
        while ((count > (1 as c_uint))) {
            var sv: c_short = *s;
            if ((sv == (0 as c_short))) {
                break;
            }
            *d = sv;
            d = d + 1;
            s = s + 1;
            count -= (1 as c_uint);
        }
        if ((count != (0 as c_uint))) {
            *d = 0 as c_short;
        }
    }
}
fn badfunc(u0: i32, u1: i32, u2: i32, u3: i32, fsname: ptr c_short, fsname_len: c_uint) -> i32 {
    var ntfsW: [5]c_short = ['N' as c_short, 'T' as c_short, 'F' as c_short, 'S' as c_short, 0 as c_short];
    var superblock: [5348]c_char = [0 as c_char, ..];
    var ret: i32 = 0;
    var ef: (ptr c_char) -> c_long = null;
    unsafe {
        ef = gextfunc;
    }
    var rv1: c_long = ef(null);
    if ((rv1 != (0 as c_long))) {
        return 0;
    }
    var rv2: c_long = ef(null);
    if ((rv2 == (0 as c_long))) {
        ef((&superblock[0]) as ptr c_char);
        lstrcpynW(fsname, (&ntfsW[0]) as ptr const c_short, fsname_len as i32);
        ret = 1;
    }
    return ret;
}
fn main() -> i32 {
    var buf: [6]c_short = [0 as c_short, ..];
    var r: i32 = badfunc(0, 0, 0, 0, (&buf[0]) as ptr c_short, 6 as c_uint);
    if (r == 0) {
        return 1;
    }
    return 0;
}
