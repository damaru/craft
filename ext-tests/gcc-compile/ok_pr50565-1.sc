// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr50565-1.c
// tags: portable c89
// c-note: the const offsets are computed by hand: &v.p[0] - &v is
// c-note: 0 because p is the first member (address arithmetic has
// c-note: no compile-time evaluation in a const initializer). The
// c-note: struct tag s is renamed s_s.
struct s_s {
    p: [2]c_char
}
var v: s_s = s_s { p: [0, ..] };
const o0: i32 = 0;
const o1: i32 = 1;
