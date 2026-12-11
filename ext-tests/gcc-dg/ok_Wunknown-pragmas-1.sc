// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/Wunknown-pragmas-1.c
// tags: portable needs-cpp
// c-note: dg-do compile -Wunknown-pragmas; the test checks that gcc warns
// c-note: exactly once for each unknown pragma (#pragma unknown1/unknown5 and
// c-note: _Pragma("unknown2".."unknown4")), including _Pragma tokens before or
// c-note: after a macro argument and inside a macro argument. SafeC has no
// c-note: preprocessor, so #define/#pragma/_Pragma are resolved by hand: the
// c-note: pragmas have no SafeC equivalent and are dropped, COMMA/FOO are
// c-note: unused after expansion, and BAR1/BAR2/BAZ1/BAZ2 expand to their
// c-note: bare argument. Each int declaration becomes a zero-initialized
// c-note: item-level var (int _Pragma("unknown2") bar1; -> bar1;, FOO(int
// c-note: _Pragma("unknown3") bar2); -> bar2;, int BAR1(bar3); -> bar3;,
// c-note: BAR2(int bar4); -> bar4;, int BAZ1(bar5); -> bar5;, int BAZ2(bar6;)
// c-note: -> bar6;, FOO(int bar7; _Pragma("unknown4")) -> bar7;).
var bar1: i32 = 0;
var bar2: i32 = 0;
var bar3: i32 = 0;
var bar4: i32 = 0;
var bar5: i32 = 0;
var bar6: i32 = 0;
var bar7: i32 = 0;
