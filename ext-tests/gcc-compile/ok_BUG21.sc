// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/BUG21.c
// tags: portable c89
// c-note: the anonymous structs become named structs Foo_s and
// c-note: Bar_s with type aliases FOO and BAR. &barp->b1[i] is
// c-note: formed as pointer arithmetic on the b1 pointer inside
// c-note: unsafe. foop->f1 is read once into a local before the
// c-note: inner loop (the loop body is empty, so f1 cannot change).
struct Foo_s {
    knock_on_wood: i32,
    f1: i32
}
type FOO = Foo_s;
struct Bar_s {
    b1: ptr FOO
}
type BAR = Bar_s;
fn Nase() -> void {
    var foop: ptr FOO = null;
    var barp: ptr BAR = null;
    for (var i: i32 = 0; i < 2; i += 1) {
        unsafe {
            foop = (*barp).b1 + (i as usize);
        }
        var lim: i32 = 0;
        unsafe {
            lim = (*foop).f1;
        }
        for (var j: i32 = 0; j < lim; j += 1) {
        }
    }
}
