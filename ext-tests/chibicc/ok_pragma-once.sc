// source: refs/chibicc/test/pragma-once.c
// tags: portable c99 needs-libc needs-cpp
// run: OK
// c-note: #pragma once and the self-include are dropped: the guarded
// c-note: second inclusion contributes nothing, so main is unchanged.
use libc = cinclude("stdlib.h");
use io = cinclude("stdio.h");
fn main() -> i32 {
    var r: c_int = io.printf("OK\n");
    return 0;
}