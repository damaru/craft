// source: refs/tinycc/tests/tests2/103_implicit_memmove.c
// tags: portable c89 needs-libc
// c-note: memmove is declared by cinclude string.h up front instead
// c-note: of the later C declaration after an implicit use;
// c-note: sizeof *a is spelled sizeof(S); ptr params are var.
use cs = cinclude("string.h");
struct S { a: i32, b: i32, c: i32, d: i32, e: [1024]i32 }
fn foo(var a: ptr S, var b: ptr S) -> i32 {
    unsafe {
        *a = *b;
    }
    return 0;
}
fn foo2(var a: ptr S, var b: ptr S) -> void {
    unsafe {
        cs.memmove(a as ptr void, b as ptr const void, sizeof(S));
    }
}
fn main() -> i32 {
    return 0;
}
