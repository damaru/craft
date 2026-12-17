// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr28865.c
// tags: portable c99 needs-libc gcc-ext
// c-note: the flexible array member b[] in struct A is concretized
// c-note: to [35]c_char (sizeof(struct A) + 31 with sizeof taken as
// c-note: 4); the string initialisers become c_char lists zero-filled
// c-note: to 35. Globals b/c are renamed gb/gc. __builtin_abort is
// c-note: rewritten as abort. foo's int *x[2] parameter (array decay)
// c-note: becomes ptr ptr i32; stores through it and the global
// c-note: field addresses are in unsafe blocks.
extern "C" {
    fn abort() -> void;
}
struct A { a: i32, b: [35]c_char }
union B { a: A, b: [35]c_char }
var gb: B = B { a: A { a: 1, b: ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, 0, ..] } };
var gc: B = B { a: A { a: 2, b: ['1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, '1' as c_char, '2' as c_char, '3' as c_char, '4' as c_char, '5' as c_char, '6' as c_char, '7' as c_char, '8' as c_char, '9' as c_char, '0' as c_char, 0, ..] } };
fn foo(xp: ptr ptr i32) -> void {
    var p: ptr ptr i32 = xp;
    unsafe {
        *p = (&gb.a.a) as ptr i32;
        p = p + 1;
        *p = (&gc.a.a) as ptr i32;
    }
}
fn main() -> i32 {
    var x: [2]ptr i32 = [null, null];
    foo((&x[0]) as ptr ptr i32);
    unsafe {
        if ((*x[0]) != 1 || (*x[1]) != 2) {
            abort();
        }
    }
    return 0;
}
