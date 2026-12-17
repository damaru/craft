// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930525-1.c
// tags: portable c89
// c-note: the tentative declaration foo_t x; is dropped in favor
// c-note: of the definition, and the struct definition is moved
// c-note: before the alias use (a forward struct declaration
// c-note: followed by its definition is not accepted).
struct foo {
    i: i32
}
type foo_t = foo;
var x: foo_t = foo { i: 10 };
