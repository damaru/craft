// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr59358.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the ptr parameter x is read through a local copy in
// c-note: unsafe. The noinline/noclone attribute is dropped and
// c-note: __builtin_abort is abort.
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr i32, y: i32) -> i32 {
    var z: i32 = 0;
    unsafe {
        var xp: ptr i32 = x;
        z = *xp;
    }
    if (y > z && y <= 16) {
        while (y > z) {
            z *= 2;
        }
    }
    return z;
}
fn main() -> i32 {
    var ii: i32 = 1;
    while (ii < 17) {
        var ip: ptr i32 = (&ii) as ptr i32;
        var jv: i32 = foo(ip, 16);
        var kv: i32 = 0;
        if (ii >= 8 && ii <= 15) {
            kv = 16 + ((ii - 8) * 2);
        } else if (ii >= 4 && ii <= 7) {
            kv = 16 + ((ii - 4) * 4);
        } else if (ii == 3) {
            kv = 24;
        } else {
            kv = 16;
        }
        if (jv != kv) {
            abort();
        }
        jv = foo(ip, 7);
        if (ii >= 7) {
            kv = ii;
        } else if (ii >= 4) {
            kv = 8 + ((ii - 4) * 2);
        } else if (ii == 3) {
            kv = 12;
        } else {
            kv = 8;
        }
        if (jv != kv) {
            abort();
        }
        ii += 1;
    }
    return 0;
}
