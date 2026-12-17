// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr53465.c
// tags: portable c89 needs-libc
// c-note: c is zero-initialized (C leaves it uninitialized but it is
// c-note: only read when b is nonzero, after c has been assigned).
// c-note: pointer indexing is inside unsafe.
const ga_arr: [2]i32 = [1, 2];
extern "C" {
    fn abort() -> void;
}
fn foo(x: ptr const i32, y: i32) -> void {
    var b: i32 = 0;
    var c: i32 = 0;
    for (var i: i32 = 0; i < y; i += 1) {
        var d: i32 = 0;
        unsafe {
            d = x[i as usize];
        }
        if (d == 0) {
            break;
        }
        if (b != 0 && d <= c) {
            abort();
        }
        c = d;
        b = 1;
    }
}
fn main() -> i32 {
    foo((&ga_arr[0]) as ptr const i32, 2);
    return 0;
}
