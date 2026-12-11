// source: refs/c-testsuite/tests/single-exec/00152.c
// tags: portable c89 needs-cpp
// review: ok
// c-note: #line line (line is 1000) renumbers the next line to 1000, so
// __LINE__ is 1000 and 1000 != __LINE__ is false; no #error fires
fn main() -> i32 {
    return 0;
}