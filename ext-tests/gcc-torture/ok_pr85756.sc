// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr85756.c
// tags: portable c89 needs-libc gcc-ext needs-cpp
// c-note: the size guard branch is taken; noipa and the empty asm
// c-note: volatile in bar are dropped (bar is an empty function);
// c-note: goto lab becomes a while(true) loop breaking when c is
// c-note: zero; uninitialized k is zero-initialized (its value is
// c-note: only stored through *l under p < m, which is false here);
// c-note: bar's parameter is renamed x to avoid the global a.
extern "C" {
    fn abort() -> void;
}
var ga: i32 = 0;
var gc: i32 = 0;
var ge: ptr i32 = null;
var gf: i32 = 0;
var gh: i32 = 10;
var gb: c_short = 0 as c_short;
var gp: c_uint = 0 as c_uint;
fn bar(x: i32) -> void {
}
fn foo() -> void {
    var j: c_uint = 1 as c_uint;
    var m: c_uint = 430523 as c_uint;
    var k: i32 = 0;
    var n: i32 = 1;
    var l: ptr i32 = null;
    unsafe {
        l = (&gh) as ptr i32;
    }
    while (true) {
        unsafe {
            gp = m;
        }
        m = (0 as c_uint) - (((~(65535 as c_uint)) | j) - (n as c_uint));
        var bv: c_short = 0 as c_short;
        unsafe {
            bv = gb;
        }
        var fv: i32 = (bv as i32) << (~(n - 8));
        unsafe {
            gf = fv;
        }
        n = (((m != (0 as c_uint)) || (bv != (0 as c_short))) as i32) ^ fv;
        unsafe {
            j = gp;
        }
        unsafe {
            if (gp < m) {
                *l = (k < 3) as i32;
            }
            if (n == 0) {
                l = (&k) as ptr i32;
            }
        }
        var cv: i32 = 0;
        unsafe {
            cv = gc;
        }
        if (cv != 0) {
            var av: i32 = 0;
            unsafe {
                av = ga;
            }
            bar(av);
        } else {
            break;
        }
    }
    var ep: ptr i32 = null;
    unsafe {
        ep = ge;
        if (*l == 0) {
            *ep = 1;
        }
    }
}
fn main() -> i32 {
    foo();
    return 0;
}
