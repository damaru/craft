// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr72802.c
// tags: portable c89 gcc-ext needs-libc needs-cpp
// c-note: The dg -fpermissive option is dropped. All implicit-int
// c-note: globals become i32 var globals; the const and volatile
// c-note: qualifiers are dropped, so reads are plain reads inside
// c-note: unsafe. The incomplete array a[] is concretised to
// c-note: [256]i32 (the largest index used is below 256). The empty
// c-note: const struct array t7[] = {} is concretised to [6]S0 zero
// c-note: entries (indices below 6 are read). The missing semicolon
// c-note: after f5 is supplied. fn2(long) and the implicitly declared
// c-note: fn4, fn5, fn7 and fn8 are extern C declarations (fn4, fn5,
// c-note: fn7 and fn8 returning i32). The zero-size local t26[] is
// c-note: concretised to [1]i32, and t28[] = {t26, t27} is spelled as
// c-note: a [2]ptr i32 holding the element addresses. fn1, fn3 and
// c-note: fn6 are implicit-int functions: fn1 returns void, fn3
// c-note: returns 0 where C falls off, and fn6 returns void.
// c-note: fn6 == 2 casts the address of fn6 to usize inside unsafe.
// c-note: The inner block i shadows the outer i and is renamed i2.
// c-note: printf(b) and printf(t23) pass an int where a format
// c-note: pointer is expected (accepted by -fpermissive); they are
// c-note: spelled with an integer-to-pointer cast inside unsafe.
// c-note: The bare global reads (g;, f;, ...) are kept as plain
// c-note: expression statements inside unsafe.
use io = cinclude("stdio.h");
extern "C" {
    fn fn2(x: c_long) -> void;
    fn fn4() -> i32;
    fn fn5() -> i32;
    fn fn7() -> i32;
    fn fn8() -> i32;
}
pragma(align(1))
struct S0 {
    f3: c_short,
    f4: f32,
    f5: i32
}
var a: [256]i32 = [0, ..];
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
var f: i32 = 0;
var g: i32 = 0;
var h: i32 = 0;
var j: i32 = 0;
var k: i32 = 0;
var l: i32 = 0;
var m: i32 = 0;
var n: i32 = 0;
var o: i32 = 0;
var p: i32 = 0;
var q: i32 = 0;
var r: i32 = 0;
var s: i32 = 0;
var t: i32 = 0;
var u: i32 = 0;
var v: i32 = 0;
var w: i32 = 0;
var x: i32 = 0;
var y: i32 = 0;
var z: i32 = 0;
var t1: i32 = 0;
var t2: i32 = 0;
var t3: i32 = 0;
var t4: i32 = 0;
var t5: i32 = 0;
var t6: i32 = 0;
var t8: i32 = 0;
var t9: i32 = 0;
var t10: i32 = 0;
var t11: i32 = 0;
var t12: i32 = 0;
var t13: i32 = 0;
var t14: i32 = 0;
var t15: i32 = 0;
var t16: i32 = 0;
var t19: i32 = 0;
var t17: i32 = 0;
var t18: i32 = 0;
var t20: i32 = 0;
var t21: i32 = 0;
var t22: i32 = 0;
var t23: i32 = 0;
var t24: i32 = 0;
var t25: i32 = 0;
var t29: ptr i32 = null;
var t7: [6]S0 = [S0 {}, ..];
fn fn1() -> void {
    unsafe {
        b = 5;
    }
}
fn fn3() -> i32 {
    unsafe {
        var t26: [1]i32 = [0];
        var t27: [10]i32 = [0, ..];
        t25 = (t25 - 1);
        if (fn4() != 0) {
            t5 = (t5 + 1);
            fn5();
            var t28: [2]ptr i32 = [null, null];
            t28[0] = ((&t26[0]) as ptr i32);
            t28[1] = ((&t27[0]) as ptr i32);
            return 0;
        }
        return 0;
    }
}
fn fn6() -> void {
    unsafe {
        var i: i32 = 0;
        var t30: i32 = 0;
        var fna: usize = (((&fn6) as ptr void) as usize);
        if (fna == (2 as usize)) {
            t30 = 1;
        }
        {
            var t31: i32 = 0;
            var i2: i32 = 0;
            while (i2 < 256) {
                t31 = i2;
                if ((i2 & 1) != 0) {
                    t31 = 0;
                }
                a[i2 as usize] = t31;
                i2 = (i2 + 1);
            }
            i2 = 0;
            while (i2 < 3) {
                t29[i2 as usize] = t6;
                i2 = (i2 + 1);
            }
            fn7();
            fn3();
            t4 = 0;
            c = 0;
            j = 0;
        }
        fn2((h as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        g;
        fn2((g as c_long));
        io.printf((b as ptr const c_char));
        f;
        fn2((f as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        e;
        fn2((e as c_long));
        io.printf((b as ptr const c_char));
        fn8();
        d;
        fn2((d as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        l;
        fn2((l as c_long));
        io.printf((b as ptr const c_char));
        k;
        fn2((k as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        io.printf((b as ptr const c_char));
        while (i != 0) {
                y;
                fn2((y as c_long));
                io.printf((b as ptr const c_char));
                x;
                fn2((x as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                w;
                fn2((w as c_long));
                io.printf((b as ptr const c_char));
                fn2((v as c_long));
                io.printf((b as ptr const c_char));
                fn2((u as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                fn2((t as c_long));
                io.printf((b as ptr const c_char));
                s;
                fn2((s as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                r;
                fn2((r as c_long));
                io.printf((b as ptr const c_char));
                fn2((q as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                fn2((p as c_long));
                io.printf("", b);
                fn2((o as c_long));
                io.printf((b as ptr const c_char));
                fn2((n as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                fn2((m as c_long));
                io.printf((b as ptr const c_char));
            i = (i + 1);
        }
        fn2((z as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        io.printf("", t3);
        t2;
        fn2((t2 as c_long));
        io.printf((b as ptr const c_char));
        t1;
        fn2((t1 as c_long));
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        while (i < 6) {
                t10;
                fn2((t10 as c_long));
                io.printf((b as ptr const c_char));
                t9;
                fn2((t9 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                t8;
                fn2((t8 as c_long));
                io.printf((b as ptr const c_char));
                fn2((t7[i as usize].f3 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                fn2((t7[i as usize].f4 as c_long));
                io.printf((b as ptr const c_char));
                fn2((t7[i as usize].f5 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                t15;
                fn2((t15 as c_long));
                io.printf((b as ptr const c_char));
                t14;
                fn2((t14 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                t13;
                fn2((t13 as c_long));
                io.printf((b as ptr const c_char));
                t12;
                fn2((t12 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                t11;
                fn2((t11 as c_long));
                io.printf((b as ptr const c_char));
                t21;
                fn2((t21 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                t20;
                fn2((t20 as c_long));
                fn2((t19 as c_long));
                if (t30 != 0) {
                    io.printf((b as ptr const c_char));
                }
                fn2((t18 as c_long));
                io.printf((b as ptr const c_char));
                fn2((t17 as c_long));
                io.printf((b as ptr const c_char));
                fn2((t16 as c_long));
                io.printf((b as ptr const c_char));
            i = (i + 1);
        }
        t24;
        t24;
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
        io.printf((t23 as ptr const c_char));
        t22;
        t22;
        if (t30 != 0) {
            io.printf((b as ptr const c_char));
        }
    }
}
