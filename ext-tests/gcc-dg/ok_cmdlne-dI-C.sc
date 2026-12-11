// source: refs/rust/src/gcc/gcc/testsuite/gcc.dg/cpp/cmdlne-dI-C.c
// tags: portable needs-cpp
// c-note: dg-do preprocess -dI -C; the file is an #include of
// c-note: cmdlne-dI-C.h (whose whole content is the comment "header file
// c-note: comment") plus the comment "comment 2"; -dI -C preserve comments
// c-note: in the preprocessed dump, checked by scanning .i for
// c-note: "#include c+omment" and "header file c+omment". SafeC has no
// c-note: preprocessor, no #include of a local header here and no
// c-note: comments to preserve, and the header holds no declarations, so
// c-note: nothing translatable remains beyond main (compile-only C
// c-note: file, no main originally).
fn main() -> i32 {
    return 0;
}
