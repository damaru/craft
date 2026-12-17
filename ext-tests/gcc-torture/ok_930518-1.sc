// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/930518-1.c
// tags: portable c89 needs-libc
// c-note: the file-scope var bar is read and written inside unsafe in
// c-note: f; *p++ is sequenced as store *p then p = p + 1 using a local
// c-note: copy of the pointer parameter.
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
var bar: i32 = 0;
fn f(p_in: ptr i32) -> void {
    var p: ptr i32 = p_in;
    var foo: i32 = 2;
    unsafe {
        while (foo > bar) {
            foo = foo - bar;
            *p = foo;
            p = p + 1;
            bar = 1;
        }
    }
}
fn main() -> i32 {
    var tab: [2]i32 = [0, 0];
    f((&tab[0]) as ptr i32);
    if (tab[0] != 2 || tab[1] != 1) {
        abort();
    }
    exit(0);
    return 0;
}
