// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/init-3.c
// tags: portable c89 gcc-ext
// c-note: the anonymous structs are named; the old GCC colon designators
// c-note: become struct literal fields and the empty initializer {} for
// c-note: the empty struct member is written empty { }.
struct empty { }
struct something { spacer: i32, foo: empty, bar: i32 }
var X: something = something { foo: empty { }, bar: 1 };
