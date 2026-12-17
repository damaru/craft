// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr58277-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the volatile qualifiers are dropped. Global pointers
// c-note: h and s start null and are set in main inside unsafe
// c-note: (item-level borrowing of var globals is E401). The
// c-note: huge v pointer array is spelled out element for
// c-note: element (175 entries, null or &u) exactly as in C.
// c-note: The uninitialized u and t1 become null / a zero array.
// c-note: The discarded read of d in fn2 is a no-op and dropped.
// c-note: var globals and pointer derefs are in unsafe blocks.
extern "C" {
    fn abort() -> void;
}
var ga: [1]i32 = [0];
var b: i32 = 0;
var c: i32 = 0;
var e: i32 = 0;
var i: i32 = 0;
var j: i32 = 0;
var k: i32 = 0;
var m: i32 = 0;
var q: [2]i32 = [1, 1];
var t: i32 = 0;
var d: i32 = 0;
var r: ptr ptr i32 = null;
var s: ptr ptr ptr i32 = null;
var f: i32 = 0;
var g: i32 = 0;
var o: i32 = 0;
var x: i32 = 0;
var h: ptr i32 = null;
var p: ptr i32 = null;
var n: c_char = 0;
fn fn1() -> void {
    unsafe {
        b = ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(b as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)];
        b = ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(b as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)];
        b = ga[(ga[(b as usize)] as usize)];
        b = ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(b as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)];
        b = ga[(ga[(ga[(ga[(ga[(ga[(ga[(ga[(b as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)] as usize)];
    }
}
fn fn2() -> i32 {
    unsafe {
        n = 0;
        while (g != 0) {
            while (true) {
                var u: ptr i32 = null;
                var v: [175]ptr ptr i32 = [
null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, null, null, null,             null, null, null, (&u) as ptr ptr i32, null, null,             null, null, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, null,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, (&u) as ptr ptr i32,             null, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, null,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, null,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32,             (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32,             (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, null, null, null,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, (&u) as ptr ptr i32, null, null, (&u) as ptr ptr i32,             (&u) as ptr ptr i32, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32, null, (&u) as ptr ptr i32,             (&u) as ptr ptr i32];
                var w: [1]ptr ptr ptr i32 = [(&v[0]) as ptr ptr ptr i32];
                var wv: ptr ptr ptr i32 = w[0];
                if (wv == null) {
                    return 0;
                }
                var pp: ptr i32 = p;
                if (*pp != 0) {
                    break;
                }
                return 0;
            }
            *h = 0;
            t += 1;
        }
        return 1;
    }
}
fn fn3() -> void {
    unsafe {
        var y: [8]ptr i32 = [null, null, null, null, null, null, null, null];
        while (i != 0) {
            x = 0;
            i += 1;
        }
        if (fn2() != 0) {
            var z: [6]ptr i32 = [null, null, null, null, null, null];
            while ((n as i32) < 1) {
                *h = 0;
                n = ((n as i32) + 1) as c_char;
            }
            var t1arr: [7]i32 = [0, 0, 0, 0, 0, 0, 0];
            while (c != 0) {
                o = t1arr[0];
                c += 1;
            }
            while (e != 0) {
                var t2: ptr ptr i32 = (&y[0]) as ptr ptr i32;
                var t3: ptr ptr ptr i32 = (&t2) as ptr ptr ptr i32;
                *t3 = (&z[0]) as ptr ptr i32;
                e -= 1;
            }
        }
        *s = null;
        n = 0;
        while (true) {
            var t4: i32 = 0;
            if (q[(n as i32) as usize] != 0) {
                break;
            }
            *r = (&t4) as ptr i32;
            n = 0;
        }
    }
}
fn main() -> i32 {
    unsafe {
        h = (&f) as ptr i32;
        s = (&r) as ptr ptr ptr i32;
        while (j != 0) {
            ga[0] = 0;
            j -= 1;
        }
        fn3();
        while (k != 0) {
            fn1();
            k += 1;
        }
        fn1();
        if (n != (0 as c_char)) {
            abort();
        }
        return 0;
    }
}
