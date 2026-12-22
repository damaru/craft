// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr40570.c
// tags: portable c89
// c-note: anything is declared in an extern block; the extern int j
// c-note: is a defined var global read inside unsafe. The forward
// c-note: declaration of foo is dropped and bar (which calls foo) is
// c-note: defined first, as calling a later fn needs no declaration.
// c-note: bar falls off the end in C; a return 0 is added.
extern "C" {
    fn anything(x: i32) -> void;
}
var j: i32 = 0;
fn bar(i: i32) -> i32 {
    foo(i);
    return 0;
}
fn foo(i: i32) -> i32 {
    var jv: i32 = 0;
    unsafe {
        jv = j;
    }
    if (jv != 0) {
        anything(jv);
    }
    return bar(i);
}
fn baz() -> i32 {
    foo(0);
    if (baz() != 0) {
        return 1;
    }
    return 0;
}
