// source: refs/c-testsuite/tests/single-exec/00137.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: the stringizing macro x(y) #y turns x(hello) into "hello", which
// concatenates with the next literal into one str; the ternary is written
// as an early return
fn main() -> i32 {
    var p: str = "hello is better than bye";
    if (p[0] as i32 != ('h' as c_char) as i32) { return 1; }
    return 0;
}