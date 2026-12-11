// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/include6.c
// tags: portable needs-cpp c99
// skip: dg-do preprocess test (-std=gnu99) whose content is '#include <stddef.h>' / '#include "stddef.h"' followed by nine #include lines with prefixed and raw string spellings of the header name (L"", u"", U"", u8"", R"()", LR"()", uR"()", UR"()", u8R"()"), each checked by a dg-error "'#include' expects ...". SafeC has no preprocessor or #include directive, so no translatable content remains.
