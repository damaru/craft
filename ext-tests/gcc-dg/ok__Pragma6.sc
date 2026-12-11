// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/_Pragma6.c
// tags: portable needs-cpp
// c-note: dg-do compile (target not solaris2, where HANDLE_PRAGMA_PACK_WITH_EXPANSION is defined); the sole declaration int i; survives. SafeC has no preprocessor, so #define push bar and #define foo _Pragma ("pack(push)") are resolved by hand: the _Pragma and the #pragma pack(push)/(pop) directives have no SafeC equivalent and are dropped, and foo expands away. int i; becomes a zero-initialized item-level var.
var i: i32 = 0;
