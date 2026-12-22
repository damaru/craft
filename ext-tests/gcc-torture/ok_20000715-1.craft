// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000715-1.c
// tags: portable c89 needs-libc
// c-note: post-increment used as a value in the ternary is sequenced into
// c-note: branches that store the old value in t/z and then increment the
// c-note: chosen variable. The file-scope x/y are renamed gx/gy so local
// c-note: x/y in test1..test3 do not shadow them; they stay var globals
// c-note: initialized 0, and their accesses in init_xy/test4/test5/test6 are
// c-note: inside unsafe. test3's xx < yy condition selects x++ or y++.
var gx: i32 = 0;
var gy: i32 = 0;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn test1() -> void {
    var x: i32 = 3;
    var y: i32 = 2;
    var t: i32 = 0;
    if (x < y) {
        t = x;
        x += 1;
    } else {
        t = y;
        y += 1;
    }
    if (t != 2) {
        abort();
    }
    if (x != 3) {
        abort();
    }
    if (y != 3) {
        abort();
    }
}
fn test2() -> void {
    var x: i32 = 3;
    var y: i32 = 2;
    var z: i32 = 0;
    if (x < y) {
        z = x;
        x += 1;
    } else {
        z = y;
        y += 1;
    }
    if (z != 2) {
        abort();
    }
    if (x != 3) {
        abort();
    }
    if (y != 3) {
        abort();
    }
}
fn test3() -> void {
    var x: i32 = 3;
    var y: i32 = 2;
    var xx: i32 = 3;
    var yy: i32 = 2;
    var t: i32 = 0;
    if (xx < yy) {
        t = x;
        x += 1;
    } else {
        t = y;
        y += 1;
    }
    if (t != 2) {
        abort();
    }
    if (x != 3) {
        abort();
    }
    if (y != 3) {
        abort();
    }
}
fn init_xy() -> void {
    unsafe {
        gx = 3;
        gy = 2;
    }
}
fn test4() -> void {
    unsafe {
        init_xy();
        var t: i32 = 0;
        if (gx < gy) {
            t = gx;
            gx += 1;
        } else {
            t = gy;
            gy += 1;
        }
        if (t != 2) {
            abort();
        }
        if (gx != 3) {
            abort();
        }
        if (gy != 3) {
            abort();
        }
    }
}
fn test5() -> void {
    unsafe {
        init_xy();
        var z: i32 = 0;
        if (gx < gy) {
            z = gx;
            gx += 1;
        } else {
            z = gy;
            gy += 1;
        }
        if (z != 2) {
            abort();
        }
        if (gx != 3) {
            abort();
        }
        if (gy != 3) {
            abort();
        }
    }
}
fn test6() -> void {
    var xx: i32 = 3;
    var yy: i32 = 2;
    unsafe {
        init_xy();
        var z: i32 = 0;
        if (xx < gy) {
            z = gx;
            gx += 1;
        } else {
            z = gy;
            gy += 1;
        }
        if (z != 2) {
            abort();
        }
        if (gx != 3) {
            abort();
        }
        if (gy != 3) {
            abort();
        }
    }
}
fn main() -> i32 {
    test1();
    test2();
    test3();
    test4();
    test5();
    test6();
    exit(0);
    return 0;
}
