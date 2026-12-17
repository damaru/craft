// source: refs/rust/src/gcc/gcc/testsuite/gcc.c-torture/compile/981223-1.c
// tags: portable c99 gcc-ext
// c-note: dg prune-output lines are dropped. __complex__ float is
// c-note: represented as a struct pair (re, im); __real__ x is x.re
// c-note: and the scalar returns expand to the matching complex value.
struct complex_f {
    re: f32,
    im: f32
}
fn func(x: complex_f) -> complex_f {
    if (x.re == 0.0) {
        return complex_f { re: 1.0, im: 0.0 };
    } else {
        return complex_f { re: 0.0, im: 0.0 };
    }
}
