// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/ucnid-16-utf8.c
// tags: portable c23
// skip: a dg-do compile test (-std=c23 -pedantic-errors) whose whole content is 86 file-scope `int <ident> = 42;` declarations named with superscript/subscript/math-symbol UTF-8 characters (²³¹⁰⁴⁵⁶⁷⁸⁹⁺⁻⁼⁽⁾₀₁₂₃₄₅₆₇₈₉₊₋₌₍₎∂∇∞𝛁𝛛𝛻𝜕𝜵𝝏𝝯𝞉𝞩𝟃, alone and after a letter), each checked only by a dg-error "stray|expected"; SafeC has no UTF-8 identifiers and its checker rejects those spellings for unrelated reasons, so the diagnostics are the whole test and no translatable content remains.
