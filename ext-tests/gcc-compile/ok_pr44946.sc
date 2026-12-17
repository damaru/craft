// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr44946.c
// tags: portable c89
// c-note: (struct C*)&a reinterprets struct A as struct C: the shared
// c-note: int prefix matches, and C.b.i overlays A.l. The reads/writes
// c-note: are spelled as those field accesses on a/l directly. a is a
// c-note: var parameter in bar because C writes through the cast.
struct A {
    i: i32,
    l: c_long
}
struct B {
    i: i32
}
struct C {
    i: i32,
    b: B
}
fn foo(a: A) -> B {
    var res: B = B { i: (a.l as i32) };
    return res;
}
fn bar(var a: A, b: B) -> void {
    a.l = b.i as c_long;
}
