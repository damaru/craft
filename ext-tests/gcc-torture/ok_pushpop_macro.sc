// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/execute/pushpop_macro.c
// tags: portable c89 needs-libc needs-cpp
// c-note: #pragma push_macro/pop_macro around the redefinition of _
// c-note: resolves by hand to the pushed value 2, a plain const here.
const macro_underscore: i32 = 2;
extern "C" {
    fn abort() -> void;
}
fn main() -> i32 {
    if (macro_underscore != 2) {
        abort();
    }
    return 0;
}
