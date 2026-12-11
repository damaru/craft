// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/assert1.c
// tags: portable needs-cpp
// c-note: dg-do compile with -Wno-deprecated; basic tests of the
// c-note: #assert/#unassert/#if #name(...) preprocessor extension
// c-note: (the GNU deprecated assertion form). SafeC has no
// c-note: preprocessor, so the assertions are resolved by hand and
// c-note: nothing remains executable: #assert abc (def/ghi/jkl) and
// c-note: #assert space ( s p a c e ) are recorded, every guarded
// c-note: `fail` (int fail) stays unexpanded because each #if
// c-note: resolves false as annotated in the C source, #unassert
// c-note: abc (jkl) then #unassert abc remove the recorded answers,
// c-note: and the final #if #space(s p a c e) expands to a lone `;`.
// c-note: The whitespace cases collapse internal runs and delete
// c-note: external whitespace, so #space (space) is false while
// c-note: s p a c e in any spacing is true. int gobble; is the only
// c-note: declaration and becomes a zero-initialized item-level var.
var gobble: i32 = 0;
