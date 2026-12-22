// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr125373.c
// tags: portable c99 gcc-ext
// c-note: __INTPTR_TYPE__ becomes isize and the bound (v - 1) is
// c-note: sequenced as (v as isize) - 1 inside unsafe (pointer
// c-note: differences go through integer casts). main gains return 0.
extern "C" {
    fn foo(x: i32) -> i32;
}
fn bar(var v: ptr i32, w: i32) -> void {
    var bound: isize = 0;
    unsafe {
        bound = (v as isize) - 1;
    }
    for (var i: i32 = 0; (i as isize) < bound; i += 1) {
        if (v != null) {
            unsafe {
                v[i as usize] = v[w as usize];
            }
        }
    }
}
fn main() -> i32 {
    var a: [4]i32 = [0, 0, 0, 0];
    bar((&a[0]) as ptr i32, 4);
    for (var i: i32 = 0; i < 4; i += 1) {
        foo(a[i as usize]);
    }
    return 0;
}
