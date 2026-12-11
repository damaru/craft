// source: refs/c-testsuite/tests/single-exec/00120.c
// tags: portable c89
// review: ok
// c-note: the anonymous struct and the anonymous enum are named at item level
enum E_00120 { X }
struct S_00120 { x: E_00120 }
var s: S_00120 = S_00120 { x: E_00120.X };
fn main() -> i32 {
    return E_00120.X as i32;
}
