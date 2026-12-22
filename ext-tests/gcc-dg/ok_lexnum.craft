// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/lexnum.c
// tags: portable needs-cpp needs-libc
// c-note: dg-do run (-trigraphs). #if DEBUG is resolved by hand
// c-note: (DEBUG undefined, so puts is the empty macro and err
// c-note: only aborts): err calls become bare abort() calls and
// c-note: puts/X-macro machinery is dropped. The trigraph
// c-note: line-splice in '#define foo 12\3\4??/5' makes foo the
// c-note: literal 12345; its #if foo != 12345 / #error check is
// c-note: resolved by hand. Escaped newlines inside the numeric
// c-note: literals (.5, 25.6) and the trailing-dot/leading-dot
// c-note: spellings (5., .5) are written plainly. main's C
// c-note: (argc, argv) parameters are unused, so they are dropped;
// f64 comparisons stay as in C. The test prints nothing.
extern "C" {
    fn abort() -> void;
}

fn main() -> i32 {
    var a: f64 = 5.0;
    var x: f64 = 0.5;
    if (a != 5.0) {
        abort();
    }
    if (x != 0.5) {
        abort();
    }
    x = 25.6;
    if (x != 25.6) {
        abort();
    }
    if ((250.0 != 25e1) || (250.0 != 25e1) || (250.0 != 2500e-1)) {
        abort();
    }
    return 0;
}
