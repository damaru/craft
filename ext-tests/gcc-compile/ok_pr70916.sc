// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr70916.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: __UINTPTR_TYPE__ maps to usize. The file-scope pointer
// c-note: initialisers e = &b and g = &f cannot be written at item level
// c-note: over var globals, so they are assigned inside unsafe at fn1 entry.
// c-note: The GNU omitted-middle ternary a & 7 ?: a is spelled out. The
// c-note: comma expression is sequenced: the left comparison (against h[c])
// c-note: is evaluated for its reads and discarded, leaving (0 || k). n and
// c-note: o start at null.
var a: i32 = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var i: i32 = 0;
var k: i32 = 0;
var e: ptr i32 = null;
var j: ptr i32 = null;
var f: ptr ptr i32 = null;
var g: ptr ptr ptr i32 = null;
var h: ptr i32 = null;
fn fn1() -> void {
    unsafe {
        e = (&b) as ptr i32;
        g = (&f) as ptr ptr ptr i32;
    }
    while (true) {
        var lbuf: [1]i32 = [0];
        var m: usize = 0 as usize;
        unsafe {
            m = ((&lbuf[0]) as ptr i32) as usize;
        }
        while (true) {
            var dv: i32 = 0;
            unsafe {
                dv = d;
            }
            if (dv == 0) {
                break;
            }
            var n: ptr ptr ptr ptr i32 = null;
            var o: ptr ptr ptr ptr ptr i32 = null;
            unsafe {
                o = (&n) as ptr ptr ptr ptr ptr i32;
            }
            var av: i32 = 0;
            var ival: i32 = 0;
            unsafe {
                av = a;
            }
            if ((av & 7) != 0) {
                ival = av & 7;
            } else {
                ival = av;
            }
            unsafe {
                i = ival;
            }
            var kv: i32 = 0;
            unsafe {
                kv = k;
                *o = (&g) as ptr ptr ptr ptr i32;
                h[c as usize];
                *e = ((0 != 0) || (kv != 0)) as i32;
            }
            var ev: i32 = 0;
            unsafe {
                ev = *e;
            }
            if (ev != 0) {
                unsafe {
                    **n = (&j) as ptr ptr i32;
                    *e = (h as usize) as i32;
                }
            }
            unsafe {
                d = d - 1;
            }
        }
    }
}
