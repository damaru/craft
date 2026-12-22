// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr87290.c
// tags: portable c89 needs-libc gcc-ext
// c-note: noipa dropped; predicate returns are spelled (cond) as i32;
// c-note: accesses to global c are inside unsafe.
extern "C" {
    fn abort() -> void;
}
var c: i32 = 0;
fn f0() -> void {
    unsafe {
        c += 1;
    }
}
fn f1(x: i32) -> i32 {
    return (x % 16 == 13) as i32;
}
fn f2(x: i32) -> i32 {
    return (x % 16 == -13) as i32;
}
fn f3(x: i32) -> void {
    if (x % 16 == 13) {
        f0();
    }
}
fn f4(x: i32) -> void {
    if (x % 16 == -13) {
        f0();
    }
}
fn main() -> i32 {
    for (var i: i32 = -30; i < 30; i += 1) {
        if (f1(13 + i * 16) != ((i >= 0) as i32) || f2(-13 + i * 16) != ((i <= 0) as i32)) {
            abort();
        }
        f3(13 + i * 16);
        var cv: i32 = 0;
        unsafe {
            cv = c;
        }
        if (cv != ((i >= 0) as i32)) {
            abort();
        }
        f4(-13 + i * 16);
        unsafe {
            cv = c;
        }
        if (cv != 1 + ((i == 0) as i32)) {
            abort();
        }
        for (var j: i32 = 1; j < 16; j += 1) {
            if (f1(13 + i * 16 + j) != 0 || f2(-13 + i * 16 + j) != 0) {
                abort();
            }
            f3(13 + i * 16 + j);
            f4(-13 + i * 16 + j);
        }
        unsafe {
            cv = c;
        }
        if (cv != 1 + ((i == 0) as i32)) {
            abort();
        }
        unsafe {
            c = 0;
        }
    }
    return 0;
}
