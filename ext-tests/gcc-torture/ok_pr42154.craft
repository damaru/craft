// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pr42154.c
// tags: portable c89 needs-libc gcc-ext
// c-note: __attribute__((noinline,noclone)) is dropped; the char
// c-note: comparison uses 'a' as c_char.
extern "C" {
    fn abort() -> void;
}
struct A_s {
    x: [1]c_char
}
fn foo(a: A_s) -> void {
    if (a.x[0] != ('a' as c_char)) {
        abort();
    }
}
fn main() -> i32 {
    var a: A_s = A_s { x: [0] };
    for (var i: i32 = 0; i < 1; i += 1) {
        a.x[i] = 'a' as c_char;
    }
    foo(a);
    return 0;
}
