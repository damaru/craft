// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/20001109-1.c
// tags: portable c89 gcc-ext
// c-note: the typedef foo alias is dropped (unused); extern bar becomes
// c-note: an item-level var. __alignof__(bar) >= __alignof__(int) holds
// c-note: for this struct (both 4), so the tst length condition
// c-note: concretizes to 1.
struct _foo { a: i32 }
var bar: _foo = _foo { a: 0 };
var tst: [1]i32 = [0];
