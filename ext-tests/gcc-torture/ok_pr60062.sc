// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr60062.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __builtin_strcmp becomes the libc strcmp declared in
// c-note: an extern "C" block. The "hello" literals become
// c-note: c_char arrays passed as ptr const c_char (a string
// c-note: literal does not coerce to a SafeC fn ptr const
// c-note: parameter). The optimize(0) attribute is dropped and
// c-note: __builtin_abort is abort. The var global a is read in
// c-note: unsafe.
extern "C" {
    fn abort() -> void;
    fn strcmp(a: ptr const c_char, b: ptr const c_char) -> c_int;
}
var a: i32 = 0;
fn foo(p1: ptr const c_char, p2: i32) -> void {
    var lit: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
    if (strcmp(p1, (&lit[0]) as ptr const c_char) != (0 as c_int)) {
        abort();
    }
}
fn bar(p1: ptr const c_char) -> void {
    var lit: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
    if (strcmp(p1, (&lit[0]) as ptr const c_char) != (0 as c_int)) {
        abort();
    }
}
fn main() -> i32 {
    var lit: [6]c_char = ['h' as c_char, 'e' as c_char, 'l' as c_char, 'l' as c_char, 'o' as c_char, 0];
    var av: i32 = 0;
    unsafe {
        av = a;
    }
    foo((&lit[0]) as ptr const c_char, av);
    bar((&lit[0]) as ptr const c_char);
    return 0;
}
