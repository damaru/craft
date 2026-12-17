// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr119291.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the _Bool locals become i32 0/1 values (bool ops are not defined
// c-note: for &); the ulong computations are sequenced explicitly; the
// c-note: lab/goto loop is kept with the goto inside unsafe; var global
// c-note: accesses are in unsafe; noipa dropped.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gc: c_long = 0;
fn foo(x: i32) -> void {
    if (x != 0) {
        abort();
    }
    unsafe {
        ga = 42;
    }
}
fn main() -> i32 {
    var e: i32 = 1;
    var av: i32 = 0;
lab:
    unsafe {
        av = ga;
    }
    if (av < 2) {
        var bv: i32 = e;
        var di: i32 = ((av != 0) as i32);
        var fi: i32 = ((bv != 0) as i32);
        var gu: c_ulong = (0 as c_ulong) - ((di & fi) as c_ulong);
        var cv: c_long = 0;
        unsafe {
            cv = gc;
        }
        var hu: c_ulong = (cv as c_ulong) & gu;
        var iu: c_ulong = ~(cv as c_ulong);
        e = (((0 as c_ulong) - (iu & hu)) as i32);
        var cv2: c_long = if (e != 0) { 1 as c_long } else { 0 as c_long };
        unsafe {
            gc = cv2;
            ga = (~e) + bv;
        }
        foo(e);
        unsafe {
            goto lab;
        }
    }
    return 0;
}
