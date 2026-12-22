// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/pr67106.c
// tags: portable c89 gcc-ext needs-cpp
// c-note: The typedef struct S S forward declaration is dropped and the
// c-note: definition is ordered first (forward declarations are E201). The
// c-note: anonymous inner struct gets the name s_inner. The dg -fpack-struct
// c-note: option becomes pragma(align(1)) on both structs.
pragma(align(1))
struct s_inner {
    s: ptr S
}
pragma(align(1))
struct S {
    inner: s_inner,
    a: i32
}
