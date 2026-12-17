// source: refs/tinycc/tests/tests2/105_local_extern.c
// tags: portable c89 needs-libc
// run: f
// run: f
// c-note: Block-scope extern/fn declarations are dropped; f is
// c-note: defined before its callers (forward declarations are not
// c-note: available), with the extern printf replaced by cinclude.
use io = cinclude("stdio.h");
fn f() -> void {
    io.printf("f\n");
}
fn bar() -> void {
    f();
}
fn foo() -> void {
    f();
}
fn main() -> i32 {
    bar();
    foo();
    return 0;
}
