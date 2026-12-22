// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20011106-1.c
// tags: portable c89
// c-note: sizeof (1, foo) converts foo to a function pointer, so it
// c-note: equals sizeof (fp); the conditional length folds to 1.
extern "C" {
    fn foo() -> void;
}
var fp: () -> void = null;
var x: [1]c_char = [0];
