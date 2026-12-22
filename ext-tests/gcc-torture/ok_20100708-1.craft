// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20100708-1.c
// tags: portable c99 needs-libc gcc-ext
// c-note: Anonymous inner struct named S_inner. Forward declaration dropped;
// c-note: noinline dropped. No sizeof/alignment is asserted, so nothing about
// c-note: alignment survives translation. Writes through the ptr parameter are
// c-note: in unsafe via a local copy.
struct S_inner { x: i32, y: i32, z: i32 }
struct S { for_alignment: f64, a: [16]S_inner }
fn f(s: ptr S) -> void {
    var sp: ptr S = s;
    unsafe {
        var i: c_uint = 0 as c_uint;
        while (i < 16 as c_uint) {
            (*sp).a[i as usize].x = 0;
            (*sp).a[i as usize].y = 0;
            (*sp).a[i as usize].z = 0;
            i += 1 as c_uint;
        }
    }
    return;
}
fn main() -> i32 {
    var s: S = S { for_alignment: 0.0 };
    f((&s) as ptr S);
    return 0;
}
