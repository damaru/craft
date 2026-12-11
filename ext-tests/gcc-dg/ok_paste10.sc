// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/paste10.c
// tags: portable needs-cpp
// skip: a dg-do preprocess test (no execution, no scan directive: it only checks that no bogus "invalid paste" warning is produced) whose whole content is three macro definitions and one file-scope invocation strcpy(tprintf("<%s>", test)) expanding to __strcpy_small(sprintf("<%s>", test)) with test undeclared; hand-expanding leaves only a call to undeclared identifiers at file scope, so nothing translatable remains.
