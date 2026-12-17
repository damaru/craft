// source: refs/8cc/test/import.c
// tags: portable c99 needs-libc needs-cpp
// c-note: print("...") from the test.h driver is written as the printf
// c-note: of the same Testing text. The file contains only #import and
// c-note: #include directives for import.h/once.h (include guards and
// c-note: #pragma once); those headers define no code the test uses, so
// c-note: the directives are dropped and only testmain remains.
use io = cinclude("stdio.h");
fn testmain() -> void {
    io.printf("Testing import ... ");;
}
