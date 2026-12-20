// source: refs/c-testsuite/tests/single-exec/00103.c
// tags: portable c89
// review: ok
fn main() -> i32 { unsafe {
    var x: i32 = 0;
    var foo: ptr void = null;
    var bar: ptr (ptr void) = null;
    x = 0;
    foo = (&x) as ptr void;
    bar = (&foo) as ptr (ptr void);
    return **(bar as ptr (ptr i32));
} }
