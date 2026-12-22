// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr69161.c
// tags: portable c89 needs-cpp
// c-note: __INTPTR_TYPE__ maps to isize. The address of the global c is
// c-note: taken inside unsafe. The (0 != g) predicate is cast to i32 before
// c-note: the > comparison and the &.
var a: c_char = 0;
var b: i32 = 0;
var c: i32 = 0;
var d: i32 = 0;
var e: i32 = 0;
fn foo() -> void {
    var f: i32 = 0;
    while (f <= 4) {
        unsafe {
            d = 0;
        }
        while (true) {
            var dv: i32 = 0;
            unsafe {
                dv = d;
            }
            if (!(dv < 20)) {
                break;
            }
            var g: isize = 0 as isize;
            unsafe {
                g = ((&c) as ptr i32) as isize;
            }
            var gt: i32 = (g != (0 as isize)) as i32;
            unsafe {
                b = b & (gt > e) as i32;
            }
            unsafe {
                d = d + 1;
            }
        }
        unsafe {
            e = e & (a as i32);
        }
        f = f + 1;
    }
}
