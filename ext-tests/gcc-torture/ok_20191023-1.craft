// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20191023-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: C function error is renamed errfn (error is reserved) and
// c-note: a is renamed afn; __attribute__((noipa)) dropped and
// c-note: __builtin_abort becomes abort(); the whole body of afn and
// c-note: the increments in main are in unsafe (var globals); switch
// c-note: becomes match, case 8 falls to the bh label in its arm.
var b: c_long = 0;
var c: c_char = 0;
var d: c_long = 0;
var e: c_long = 0;
var f: c_long = 0;
var i: c_long = 0;
var g: c_char = 0;
var h: c_char = 0;
var j: c_char = 0;
var k: c_char = 0;
var aa: ptr i32 = null;
extern "C" {
    fn abort() -> void;
}
fn errfn() -> void {
    abort();
}
fn see_me_here() -> void {
}
fn aaa() -> void {
}
fn afn() -> void {
    unsafe {
        var am: c_long = 0;
        var ao: c_long = 0;
        if (aa == null) {
            aaa();
            if (j != 0) {
                goto ay;
            }
        }
        return;
    ay:
        aaa();
        if (k != 0) {
            aaa();
            goto az;
        }
        return;
    az:
        if (i != 0) {
            if (g != 0) {
                if (h != 0) {
                    if (e != 0) {
                        goto bd;
                    }
                }
            }
        }
        return;
    bd:
        am = 0;
        while (am < e) {
            var cv: i32 = c as i32;
            match (cv) {
                8 => { goto bh; }
                4 => { return; }
                default => {}
            }
        bh:
            if (am >= 0) {
                b = -am;
            }
            ao = am + b;
            f = ao & (7 as c_long);
            if (f == 0) {
                see_me_here();
            }
            if (ao >= 0) {
                am += 1;
            } else {
                errfn();
            }
        }
    }
}
fn main() -> i32 {
    unsafe {
        j = ((j as i32) + 1) as c_char;
        k = ((k as i32) + 1) as c_char;
        i = i + 1;
        g = ((g as i32) + 1) as c_char;
        h = ((h as i32) + 1) as c_char;
        e = 1;
    }
    afn();
    return 0;
}
