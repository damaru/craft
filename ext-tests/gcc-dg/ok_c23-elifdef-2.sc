// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/c23-elifdef-2.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -std=c23 -pedantic-errors, erroneous usages:
// #elifdef/#elifndef without #if (4x), after #else (4x), with extra tokens
// (4x), with no macro name (2x) and with a non-identifier name (2x), each a
// dg-error in C. SafeC has no preprocessor and no #elifdef/#elifndef
// directives, so the 16 diagnostics are hand-resolved to inert item-level
// error("...") calls (parsed but never evaluated or checked, as in
// ok_20000209-1.sc), one per C dg-error, in order. As in the C file only
// the four without-#if errors are unconditional; the other twelve sit in
// groups whose enclosing #if/#else makes them fire as dg-error expects
// (after-#else groups, and #if 0 groups for the syntax errors). Nothing
// else remains.
error("'#elifdef' without '#if'");
error("'#elifdef' without '#if'");
error("'#elifndef' without '#if'");
error("'#elifndef' without '#if'");
error("'#elifdef' after '#else'");
error("'#elifdef' after '#else'");
error("'#elifndef' after '#else'");
error("'#elifndef' after '#else'");
error("extra tokens at end of '#elifdef' directive");
error("extra tokens at end of '#elifdef' directive");
error("extra tokens at end of '#elifndef' directive");
error("extra tokens at end of '#elifndef' directive");
error("no macro name given in '#elifdef' directive");
error("no macro name given in '#elifndef' directive");
error("macro names must be identifiers");
error("macro names must be identifiers");
