// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/e.c
// tags: portable c89
// c-note: dg -std=gnu89 dropped. bar is implicitly declared in C;
// c-note: it is declared extern "C" here. foo falls off the end in
// c-note: C; a return 0 is added.

extern "C" {
    fn bar() -> i32;
}
fn foo(var a: c_short, p: ptr i32, s: ptr c_short) -> i32 {
    for (var i: i32 = 10; i >= 0; i -= 1) {
        a = bar() as c_short;
        unsafe {
            p[i as usize] = a as i32;
            s[i as usize] = a;
        }
    }
    return 0;
}
