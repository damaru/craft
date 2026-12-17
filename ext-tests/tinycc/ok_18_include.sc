// source: refs/tinycc/tests/tests2/18_include.c
// tags: portable c89 needs-libc needs-cpp
// run: including
// run: included
// run: done
// run: has_include
// run: has_include
// run: has_include_next
// run: has_include_next
// run: counter 0
// c-note: 18_include.h (printf included) and 18_include2.h
// c-note: (#pragma once printf counter __COUNTER__) are inlined by
// c-note: hand; __has_include tests for the present header print,
// c-note: the not-found ones do not, and pragma once suppresses
// c-note: the later two inclusions of 18_include2.h.
use io = cinclude("stdio.h");
fn main() -> i32 {
    io.printf("including\n");
    io.printf("included\n");
    io.printf("done\n");
    io.printf("has_include\n");
    io.printf("has_include\n");
    io.printf("has_include_next\n");
    io.printf("has_include_next\n");
    io.printf("counter 0\n");
    return 0;
}
