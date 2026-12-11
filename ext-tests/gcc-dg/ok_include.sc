// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/trad/include.c
// tags: portable needs-cpp
// skip: dg-do preprocess traditional-cpp test whose whole content is "#define builtins 1" followed by "#include <builtins.h>", checking only that the macro is not expanded inside the <> of the #include line (dg-bogus "No such file or directory" in trad mode, because trad/builtins.h exists and is found); SafeC has no preprocessor or macro expansion in include names, so no translatable content remains.
