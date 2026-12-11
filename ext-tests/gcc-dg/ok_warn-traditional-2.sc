// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/warn-traditional-2.c
// tags: portable c99 needs-cpp
// c-note: -Werror=traditional warning probe dropped; #assert/#define/#if/#elif preprocessor probes resolved by hand; surviving declarations kept as numeric byte values since SafeC string escapes \x/\a/\u are not available (E100); \u0F43 as its UTF-8 bytes
var x: [1]c_uchar = [0];
var y: [1]c_uchar = [7];
var z: [3]c_uchar = [224, 188, 131];
