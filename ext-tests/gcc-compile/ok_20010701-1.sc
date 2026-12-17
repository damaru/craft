// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20010701-1.c
// tags: portable c89 gcc-ext
// c-note: the __noreturn__ and __format__ attributes have no SafeC
// c-note: spelling and are dropped; the declarations (one variadic)
// c-note: become extern "C" declarations.
extern "C" {
    fn foo(fmt: ptr const c_char, ...) -> void;
    fn bar() -> void;
}