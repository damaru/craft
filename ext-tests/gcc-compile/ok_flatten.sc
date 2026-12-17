// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/flatten.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((flatten)) on the declaration is dropped
// c-note: (an inlining hint with no SafeC equivalent; unobservable
// c-note: in check mode), so the declaration becomes an extern "C"
// c-note: declaration. main falls off the end in C; return 0 added.

extern "C" {
    fn you_shall_not_flatten_me() -> i32;
}
fn main() -> i32 {
    you_shall_not_flatten_me();
    return 0;
}
