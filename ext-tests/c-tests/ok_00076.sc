// source: refs/c-testsuite/tests/single-exec/00076.c
// flags: --lint unreachable_code=allow
// tags: portable c89
// review: ok
fn main() -> i32 {
    if (if false { 1 } else { 0 } != 0) { return 1; }
    if (if true { 0 } else { 1 } != 0) { return 2; }
    return 0;
}
