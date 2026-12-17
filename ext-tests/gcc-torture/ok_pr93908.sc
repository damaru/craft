// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr93908.c
// tags: portable c89 needs-libc gcc-ext
// c-note: bit-fields e,f,g,h,i,j,k become plain i32 fields (the test
// c-note: only checks that they stay zero and that k is set to -1, no
// c-note: layout assertion); noipa/always_inline are dropped. The
// c-note: function-local static cnt becomes a file-scope var, baz
// c-note: returns ptr Tdata directly instead of void *, and every
// c-note: global or pointer-field access is inside unsafe.
struct Tdata { b: i32, c: i32, d: c_ushort, e: i32, f: i32, g: i32, h: i32, i: i32, j: i32, k: i32 }
struct Sbuf { s: Tdata, c: [64]c_char }
var buf_g: [2]Sbuf = [Sbuf { s: Tdata { b: 0, c: 0, d: 0 as c_ushort, e: 0, f: 0, g: 0, h: 0, i: 0, j: 0, k: 0 }, c: [0, ..] }, Sbuf { s: Tdata { b: 0, c: 0, d: 0 as c_ushort, e: 0, f: 0, g: 0, h: 0, i: 0, j: 0, k: 0 }, c: [0, ..] }];
var cnt_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn baz() -> ptr Tdata {
    unsafe {
        var idx: i32 = cnt_g;
        cnt_g += 1;
        var bp: ptr Sbuf = (&buf_g[idx]) as ptr Sbuf;
        return (&(*bp).s) as ptr Tdata;
    }
}
fn bar(a: ptr const c_char) -> ptr Tdata {
    var s: ptr Tdata = baz();
    unsafe {
        (*s).b = 1;
        (*s).k = 0 - 1;
    }
    return s;
}
fn foo(x: ptr const c_char, y: ptr ptr Tdata) -> void {
    var l: ptr Tdata = bar(x);
    var m: ptr Tdata = bar(x);
    unsafe {
        y[0] = l;
        y[1] = m;
    }
}
fn main() -> i32 {
    var r: [2]ptr Tdata = [null, null];
    var dummy: [4]c_char = ['f' as c_char, 'o' as c_char, 'o' as c_char, 0];
    foo((&dummy[0]) as ptr const c_char, (&r[0]) as ptr ptr Tdata);
    unsafe {
        var r0: ptr Tdata = r[0];
        if ((*r0).e != 0 || (*r0).f != 0 || (*r0).g != 0 || (*r0).h != 0 || (*r0).i != 0 || (*r0).j != 0 || (*r0).k != (0 - 1)) {
            abort();
        }
        var r1: ptr Tdata = r[1];
        if ((*r1).e != 0 || (*r1).f != 0 || (*r1).g != 0 || (*r1).h != 0 || (*r1).i != 0 || (*r1).j != 0 || (*r1).k != (0 - 1)) {
            abort();
        }
    }
    return 0;
}
