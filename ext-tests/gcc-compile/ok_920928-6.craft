// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/920928-6.c
// tags: portable c89
// c-note: the anonymous struct is named anon_s. The initializer of i
// c-note: is the address difference of v.c and v; c is the first field,
// c-note: so the offset is 0 and is folded to the literal (pointer
// c-note: subtraction and address-of globals have no item-level form).
struct anon_s {
    c: i32
}
var v: anon_s = anon_s { c: 0 };
var i: c_short = 0;
