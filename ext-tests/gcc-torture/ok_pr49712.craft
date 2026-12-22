// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr49712.c
// tags: portable c89 needs-libc
// c-note: globals a/b/c/d/e are renamed ga/gb/gc/gd/ge; every access is
// c-note: inside unsafe. The argument evaluation in foo(a[b] = 0, bar())
// c-note: is sequenced assignment-first, then the call.
var ga: [2]i32 = [0, ..];
var gb: i32 = 0;
var gc: i32 = 0;
var gd: i32 = 0;
var ge: i32 = 0;
fn foo(x: i32, y: i32) -> void {
}
fn bar() -> i32 {
    unsafe {
        while (gd <= 0) {
            for (var i: i32 = 0; i < 4; i += 1) {
                ge = 0;
                while (ge != 0) {
                    ge = 1;
                }
            }
            gd = 1;
        }
    }
    return 0;
}
fn main() -> i32 {
    unsafe {
        gb = 0;
        while (gb < 2) {
            while (gc != 0) {
                ga[gb as usize] = 0;
                foo(ga[gb as usize], bar());
            }
            gb = gb + 1;
        }
    }
    return 0;
}
