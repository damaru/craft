// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr80153.c
// tags: portable c89 needs-libc gcc-ext
// c-note: forward prototypes are dropped and definitions reordered (no
// c-note: bodiless declarations); __attribute__((noinline)) dropped;
// c-note: __builtin_strlen becomes a plain strlen extern call; the
// c-note: "oops!" literal becomes a const c_char array; the global i is
// c-note: renamed ig so it does not shadow main's local i; global
// c-note: accesses are in unsafe.
const opstring: [7]c_char = ['o' as c_char, 'o' as c_char, 'p' as c_char, 's' as c_char, '!' as c_char, '\n' as c_char, 0 as c_char];
var buf: ptr const c_char = null;
var l: i32 = 0;
var ig: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn strlen(s: ptr const c_char) -> usize;
}
fn check(c1: i32, c2: i32, val: i32) -> void {
    if (val == 0) {
        abort();
    }
}
fn _fputs(s: ptr const c_char) -> void {
    unsafe {
        buf = s;
        ig = 0;
        l = strlen(buf) as i32;
    }
}
fn _fgetc() -> c_char {
    unsafe {
        var val: c_char = buf[ig as usize];
        ig += 1;
        if (ig > l) {
            return (0 as c_char) - (1 as c_char);
        } else {
            return val;
        }
    }
}
fn main() -> i32 {
    _fputs((&opstring[0]) as ptr const c_char);
    var i: i32 = 0;
    var slen: i32 = strlen((&opstring[0]) as ptr const c_char) as i32;
    while (i < slen) {
        var c1c: i32 = 0;
        var sc: i32 = 0;
        unsafe {
            c1c = _fgetc() as i32;
            sc = opstring[i] as i32;
        }
        check(c1c, sc, ((c1c == sc) as i32));
        i += 1;
    }
    return 0;
}
