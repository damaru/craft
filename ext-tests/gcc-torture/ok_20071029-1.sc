// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20071029-1.c
// tags: portable c89 needs-libc needs-cpp gcc-ext
// c-note: the function test is renamed testf (test is a reserved name in
// c-note: SafeC); its static counter becomes the file-scope var stat_i;
// c-note: __attribute__((noinline)) is dropped; the anonymous struct
// c-note: inside union T is named TF; the compound literal in main
// c-note: becomes one reused local tv (C reuses the same object each
// c-note: iteration); the goto again/loop loops become while loops with
// c-note: the f1/f9 assignments sequenced explicitly (i++ post-increment
// c-note: of the checked counter and cnt++ in the compound literal).
struct TF {
    f1: i32,
    f2: i32,
    f3: i32,
    f4: i32,
    f5: i32,
    f6: i32,
    f7: i32,
    f8: i32,
    f9: c_long,
    f10: c_long,
    f11: i32,
}
union T {
    f: TF,
    s: [56]c_char,
    a: c_long,
}
var stat_i: i32 = 11;
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn testf(t: ptr T) -> void {
    unsafe {
        var oldi: i32 = stat_i;
        stat_i += 1;
        if ((*t).f.f1 != oldi) {
            abort();
        }
        if ((*t).f.f2 != 0 || (*t).f.f3 != 0 || (*t).f.f4 != 0 || (*t).f.f5 != 0 || (*t).f.f6 != 0 || (*t).f.f7 != 0 || (*t).f.f8 != 0 || (*t).f.f9 != (0 as c_long) || (*t).f.f10 != (0 as c_long) || (*t).f.f11 != 0) {
            abort();
        }
        if (stat_i == 20) {
            exit(0);
        }
    }
}
fn foo(var i: i32) -> void {
    var tv: T = T { f: TF { f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0, f8: 0, f9: 0 as c_long, f10: 0 as c_long, f11: 0 } };
    while (true) {
        i += 1;
        tv = T { f: TF { f1: i, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0, f8: 0, f9: 0 as c_long, f10: 0 as c_long, f11: 0 } };
        testf((&tv) as ptr T);
    }
}
fn main() -> i32 {
    var tv: T = T { f: TF { f1: 0, f2: 0, f3: 0, f4: 0, f5: 0, f6: 0, f7: 0, f8: 0, f9: 0 as c_long, f10: 0 as c_long, f11: 0 } };
    var t1: ptr T = null;
    var t2: ptr T = null;
    var cnt: i32 = 0;
    while (true) {
        t2 = t1;
        t1 = (&tv) as ptr T;
        unsafe {
            (*t1).f.f9 = cnt as c_long;
        }
        cnt += 1;
        if (cnt >= 3) {
            break;
        }
    }
    unsafe {
        if (t1 != t2 || (*t1).f.f9 != (2 as c_long)) {
            abort();
        }
    }
    foo(10);
    return 0;
}
