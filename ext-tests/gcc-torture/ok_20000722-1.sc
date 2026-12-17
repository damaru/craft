// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/20000722-1.c
// tags: portable c99 needs-libc
// c-note: struct s is named S; foo is defined before bar and main to
// c-note: satisfy SafeC ordering (C had forward declarations). bar's
// c-note: compound literal &(struct s){"hi", 1} becomes a local S tmp whose
// c-note: p points at a local [3]c_char hi spelling "hi" and t = 1; foo's
// c-note: p->t read/write is inside unsafe.
struct S { p: ptr c_char, t: i32 }
extern "C" {
    fn abort() -> void;
    fn exit(status: c_int) -> void;
}
fn foo(p: ptr S) -> void {
    unsafe {
        if ((*p).t != 1) {
            abort();
        }
        (*p).t = 2;
    }
}
fn bar() -> void {
    var hi: [3]c_char = ['h' as c_char, 'i' as c_char, 0];
    var tmp: S = S { p: (&hi[0]) as ptr c_char, t: 1 };
    foo((&tmp) as ptr S);
}
fn main() -> i32 {
    bar();
    bar();
    exit(0);
    return 0;
}
