// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr98199.c
// tags: portable c89 gcc-ext
// c-note: __attribute__((packed)) on struct B and the bit-fields
// c-note: (signed : 20, const int : 30, signed e : 20, signed : 18)
// c-note: are dropped; the fields are rewritten as plain integers.
// c-note: Only the initialised value of l.e (0) is observed by foo.
struct A { a: c_long, d: c_short, c: i32, f: i32, e: i32, g: i32 }
struct B { a: i32, i: i32, j: c_short, k: A, e: i32, g: i32 }
struct C { a: c_short, i: c_uint, k: c_uint, d: B, e: i32 }
const l: C = C { a: 1, i: 6, k: 0, d: B { a: 0, i: 0, j: 0, k: A { a: 0, d: 0, c: 0, f: 0, e: 0, g: 0 }, e: 0, g: 0 }, e: 0 };
fn foo() -> i32 {
    return (l.e != 0) as i32;
}
