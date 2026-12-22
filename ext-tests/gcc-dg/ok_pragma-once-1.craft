// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/pragma-once-1.c
// tags: portable needs-cpp c99
// c-note: dg-do compile (-I.); include chain pragma-once-1a.h ->
// c-note: ../pragma-once-1b.h (#pragma once) -> pragma-once-1c.h ->
// c-note: pragma-once-1b.h again, then pragma-once-1d.h -> the same
// c-note: 1b.h again. Hand-resolved: every header is include-guarded
// c-note: / #pragma once and carries no declarations, so both
// c-note: includes resolve to nothing. main added (compile-only
// c-note: file).
fn main() -> i32 {
    return 0;
}
