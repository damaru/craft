// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/930326-1.c
// tags: portable c89
// c-note: the anonymous struct is named s_s. The initializer
// c-note: difference s.f - &s.b cannot be formed at item level
// c-note: (no unsafe context there), so it is folded: in a struct
// c-note: of chars there is no padding, b is at offset 1 and f at
// c-note: offset 2, a distance of one char element.
struct s_s {
    a: c_char,
    b: c_char,
    f: [3]c_char
}
var s: s_s = s_s { a: 0, b: 0, f: [0, ..] };
const i: c_long = 1;
const j: c_longlong = 1;
