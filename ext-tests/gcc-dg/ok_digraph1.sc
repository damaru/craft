// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/digraph1.c
// tags: portable needs-cpp
// c-note: dg-do compile -std=iso9899:199409; checks digraphs are on under
// c-note: c94, for both preprocessor (%:define) and compiler (<% %> and
// c-note: <::>). Hand-expanded (SafeC has no digraphs and no preprocessor):
// c-note: %:define glue defines glue, so the #ifndef glue / #error does not
// c-note: fire; main's digraph signature (int argc, char *argv<::>) becomes
// c-note: the SafeC spelling main(argc: i32, argv: ptr ptr c_char) and the
// c-note: <% %> body becomes the ordinary { } body. argv is a char **, so it
// c-note: is ptr ptr c_char.
fn main(argc: i32, argv: ptr ptr c_char) -> i32 {
    return 0;
}
