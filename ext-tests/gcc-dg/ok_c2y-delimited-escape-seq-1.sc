// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c2y-delimited-escape-seq-1.c
// tags: portable needs-cpp needs-libc c99
// skip: the C file is only "#include \"../../c-c++-common/cpp/delimited-escape-seq-1.c\"", which is entirely three file-scope char32_t* definitions (a, b, c) holding U-prefixed strings with delimited escape sequences (\u{1234}, \x{1234}, \o{1234}) plus a dg-warning check that delimited escapes are valid only in C2y; SafeC has no char32_t / U-string type, no delimited escapes, and no #warning, so nothing translatable remains.
