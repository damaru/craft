// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr52979-2.c
// tags: portable c89 needs-libc gcc-ext
// c-note: the packed bit-field struct is rewritten with plain i32
// c-note: fields: the test only reads/writes the logical field values
// c-note: (no sizeof or layout access), so the packed attribute and
// c-note: the 31/6-bit widths are dropped. globals a/b/c/d/e are
// c-note: renamed ga/gb_st/gc_g/gd_g/ge_g; accesses are inside unsafe.
struct S_s { g: i32, h: i32 }
var ga: S_s = S_s { g: 1, h: 0 };
var gb_st: S_s = S_s { g: 1, h: 0 };
var gc_g: i32 = 0;
var gd_g: i32 = 0;
var ge_g: i32 = 0;
extern "C" {
    fn abort() -> void;
}
fn foo() -> void {
}
fn bar_fn() -> void {
    unsafe {
        ga.h = 1;
        var f: S_s = S_s { g: 0, h: 0 };
        gb_st = f;
        ge_g = 0;
        if (gd_g != 0) {
            gc_g = ga.g;
        }
    }
}
fn baz() -> void {
    bar_fn();
    unsafe {
        ga = gb_st;
    }
}
fn main() -> i32 {
    baz();
    var gv: i32 = 0;
    unsafe {
        gv = ga.g;
    }
    if (gv != 0) {
        abort();
    }
    return 0;
}
