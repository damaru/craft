// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr38343-2.c
// tags: portable c89 gcc-ext
// c-note: __builtin_stpcpy is rewritten as a manual copy loop from
// c-note: a named str const, returning a pointer to the terminator
// c-note: (index 5). The "01000" initializer is spelled with integer
// c-note: codes. s is a var global accessed inside unsafe.
struct S {
    f: [6]c_char
}
var s: [1]S = [S { f: [49, 48, 48, 48, 48, 0] }];
const lit: str = "S0022";
fn foo() -> ptr c_char {
    var i: usize = 0;
    while (true) {
        var cv: c_char = 0;
        unsafe {
            cv = lit[i] as c_char;
            s[0].f[i] = cv;
        }
        if (cv == (0 as c_char)) {
            break;
        }
        i += 1;
    }
    unsafe { return (&s[0].f[i]) as ptr c_char; }
}
